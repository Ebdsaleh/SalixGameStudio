// Test infrastructure: Reusable value constructors create authored EntityArchetype/ElementArchetype
// snapshots without a live Realm. TempRealm owns only a uniquely created temporary directory, which its
// destructor removes; tests must never point it at a user project.

#pragma once
#include <doctest.h>
#include <Editor/Archetypes.h>
#include <Salix/reflection/ByteMirror.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace EditorCri {
    using namespace Salix;
    // Converts a numeric fixture ID to a real SimpleGuid; use explicit values to test identity ordering
    // without relying on the global ID generator.
    inline SimpleGuid id(uint64_t value) { return SimpleGuid::from_value(value); }
    // The function-local static registers reflection metadata exactly once across users of this fixture,
    // before YAML-backed archetypes are exercised.
    inline void register_types() {
        static const bool registered = [] { ByteMirror::register_all_types(); return true; }();
        (void)registered;
    }
    // Constructs a minimal authored entity record with a stable test ID and name, leaving optional
    // component data for the individual scenario.
    inline EntityArchetype entity(uint64_t value = 10001, const char* name = "Player") {
        EntityArchetype e; e.id = id(value); e.name = name; return e;
    }
    // Builds reflected component metadata using YAML::Load and a fixed default owner; tests should override
    // owner_id when the intended hierarchy differs.
    inline ElementArchetype element(const char* type = "Transform", uint64_t value = 20001,
                                    const char* yaml = "{name: Transform}") {
        ElementArchetype e; e.id = id(value); e.owner_id = id(10001);
        e.type_name = type; e.name = type; e.data = YAML::Load(yaml); return e;
    }
    // Each case gets an exclusively created directory; cleanup is limited to that directory.
    // RAII fixture retries unique names under the system temporary directory and deletes only the directory
    // it successfully created. Copying is disabled to avoid double cleanup.
    class TempRealm {
        std::filesystem::path dir;
    public:
        TempRealm() {
            static std::atomic<unsigned long> serial{0};
            const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
            for (int n = 0; n < 100; ++n) {
                auto candidate = std::filesystem::temp_directory_path() /
                    ("salix-editor-cri-" + std::to_string(tick) + "-" + std::to_string(serial++));
                if (std::filesystem::create_directory(candidate)) { dir = candidate; return; }
            }
            throw std::runtime_error("Cannot create unique Editor CRI fixture directory");
        }
        TempRealm(const TempRealm&) = delete;
        TempRealm& operator=(const TempRealm&) = delete;
        ~TempRealm() { std::error_code ec; std::filesystem::remove_all(dir, ec); }
        std::string path() const { return (dir / "fixture.realm").string(); }
        std::string write(const std::string& yaml) const {
            std::ofstream out(path(), std::ios::binary);
            out << yaml;
            out.close();
            if (!out) throw std::runtime_error("Cannot write Editor CRI fixture");
            return path();
        }
    };
}
