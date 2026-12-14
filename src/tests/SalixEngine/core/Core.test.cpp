#include <doctest.h>
#include <Salix/core/Core.h>
#include <filesystem>
#include <string>

namespace {
// Fixture: The guard snapshots the previously selected root and restores it on scope exit. Each case may mutate the process-wide path, yet the next test sees the original value; this helper does not create or delete directories.
struct Batch1647ProjectRootGuard {
    std::filesystem::path original = Salix::g_project_root_path;
    ~Batch1647ProjectRootGuard() { Salix::g_project_root_path = original; }
};
}

// Test contract: Core exposes the process-wide project root as a mutable filesystem::path. Every case uses an RAII guard so temporary assignments cannot leak into later tests or the maintainer's workspace. Lexical path storage and filesystem resolution are deliberately separate.
TEST_SUITE("Salix::core::CoreBatch1647") {
    // Why: Explicitly clear the path and check emptiness: callers can represent a project-not-selected state without a magic directory name.
    TEST_CASE("project root global accepts an empty path") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path.clear();
        CHECK(Salix::g_project_root_path.empty());
    }

    // Why: Assign a relative Projects/Example path; the global stores the caller's exact path object, not a forced absolute path.
    TEST_CASE("project root global preserves a relative project directory") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Projects") / "Example";
        CHECK(Salix::g_project_root_path == std::filesystem::path("Projects") / "Example");
    }

    // Why: Use components containing spaces and read filename/parent separately; project names must not be split on whitespace.
    TEST_CASE("project root global preserves spaces in path components") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("My Projects") / "Space Game";
        CHECK(Salix::g_project_root_path.filename() == "Space Game");
        CHECK(Salix::g_project_root_path.parent_path().filename() == "My Projects");
    }

    // Why: A second assignment replaces the complete previous root, including stale child components from another project.
    TEST_CASE("project root global replacement overwrites complete previous value") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = "First/Project";
        Salix::g_project_root_path = "Second/Project";
        CHECK(Salix::g_project_root_path == std::filesystem::path("Second/Project"));
    }

    // Why: Retain the address of the global path across assignments; the variable is stable even though its stored value changes.
    TEST_CASE("project root global reference remains stable across assignments") {
        Batch1647ProjectRootGuard guard;
        auto* address = &Salix::g_project_root_path;
        Salix::g_project_root_path = "One";
        Salix::g_project_root_path = "Two";
        CHECK(&Salix::g_project_root_path == address);
    }

    // Why: Mutating through a reference must affect the global value; there is no hidden copy or setter needed for this symbol.
    TEST_CASE("project root global can be mutated through a retained reference") {
        Batch1647ProjectRootGuard guard;
        auto& root = Salix::g_project_root_path;
        root = "Referenced/Project";
        CHECK(Salix::g_project_root_path == std::filesystem::path("Referenced/Project"));
    }

    // Why: Copy the current path, modify the copy, and confirm the process-wide selection remains unchanged.
    TEST_CASE("copying project root path creates independent value storage") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = "Source/Project";
        auto copy = Salix::g_project_root_path;
        copy /= "Assets";
        CHECK(Salix::g_project_root_path == std::filesystem::path("Source/Project"));
        CHECK(copy.filename() == "Assets");
        CHECK(copy.parent_path() == Salix::g_project_root_path);
    }

    // Why: Keep raw parent-traversal segments until an explicit lexically_normal call; silently normalizing would erase caller evidence.
    TEST_CASE("project root global does not silently lexically normalize parent traversal") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Projects") / ".." / "Game";
        CHECK(Salix::g_project_root_path != Salix::g_project_root_path.lexically_normal());
        CHECK(Salix::g_project_root_path.lexically_normal() == std::filesystem::path("Game"));
    }

    // Why: Assign a filename ending in .salixproj to show that the global itself does not validate directory-versus-file intent.
    TEST_CASE("project root global retains project file extension when assigned a file path") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Projects") / "demo.salixproj";
        CHECK(Salix::g_project_root_path.extension() == ".salixproj");
        CHECK(Salix::g_project_root_path.stem() == "demo");
    }

    // Why: Change the shared root temporarily and restore the snapshot within the guarded scope; prevents cross-case contamination.
    TEST_CASE("sequential project root mutations can return to original guarded value") {
        const auto before = Salix::g_project_root_path;
        {
            Batch1647ProjectRootGuard guard;
            Salix::g_project_root_path = "Temporary/Root";
            CHECK(Salix::g_project_root_path == std::filesystem::path("Temporary/Root"));
        }
        CHECK(Salix::g_project_root_path == before);
    }
}

TEST_SUITE("Salix::core::CoreBatch6447") {
    // Why: Even a single-component path has a filename and no parent; code must handle that boundary without a fabricated root.
    TEST_CASE("batch6447 project root preserves a single filename component") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = "Batch6447";
        CHECK(Salix::g_project_root_path.filename() == "Batch6447");
        CHECK(Salix::g_project_root_path.parent_path().empty());
    }

    // Why: Appending Assets uses normal filesystem::path components; no manual separator concatenation is required.
    TEST_CASE("batch6447 project root append creates expected child component") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = "Root6447";
        Salix::g_project_root_path /= "Assets";
        CHECK(Salix::g_project_root_path.filename() == "Assets");
        CHECK(Salix::g_project_root_path.parent_path().filename() == "Root6447");
    }

    // Why: Reassigning the global discards old nested components, so switching projects cannot inherit an earlier Assets tail.
    TEST_CASE("batch6447 project root replacement discards prior child components") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Old6447") / "Assets";
        Salix::g_project_root_path = "New6447";
        CHECK(Salix::g_project_root_path == std::filesystem::path("New6447"));
    }

    // Why: An explicit dot component stays in the stored path but disappears after lexical normalization, illustrating value versus resolution.
    TEST_CASE("batch6447 project root preserves dot component text before normalization") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Root6447") / "." / "Game";
        CHECK(Salix::g_project_root_path != Salix::g_project_root_path.lexically_normal());
        CHECK(Salix::g_project_root_path.lexically_normal() == std::filesystem::path("Root6447") / "Game");
    }

    // Why: A copied path owns its own storage: clearing it must not clear the process-wide project root.
    TEST_CASE("batch6447 copied root can be cleared without clearing global") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Root6447") / "Game";
        auto copy = Salix::g_project_root_path;
        copy.clear();
        CHECK(copy.empty());
        CHECK_FALSE(Salix::g_project_root_path.empty());
    }

    // Why: Clearing a previously populated root is a supported sentinel operation before another project is chosen.
    TEST_CASE("batch6447 global root may be cleared after populated assignment") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Root6447") / "Game";
        Salix::g_project_root_path.clear();
        CHECK(Salix::g_project_root_path.empty());
    }

    // Why: An extensionless project directory reports an empty extension while preserving its stem.
    TEST_CASE("batch6447 extensionless root reports empty extension") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Projects") / "Batch6447";
        CHECK(Salix::g_project_root_path.extension().empty());
        CHECK(Salix::g_project_root_path.stem() == "Batch6447");
    }

    // Why: Assigned .realm suffix remains ordinary path text; the global path variable is not a Realm filename parser.
    TEST_CASE("batch6447 dot extension root preserves full filename") {
        Batch1647ProjectRootGuard guard;
        Salix::g_project_root_path = std::filesystem::path("Projects") / "Batch6447.realm";
        CHECK(Salix::g_project_root_path.extension() == ".realm");
        CHECK(Salix::g_project_root_path.filename() == "Batch6447.realm");
    }

    // Why: A retained reference sees replacement assignments immediately, unlike a copied snapshot.
    TEST_CASE("batch6447 retained reference sees subsequent complete assignment") {
        Batch1647ProjectRootGuard guard;
        auto& retained = Salix::g_project_root_path;
        Salix::g_project_root_path = "Before6447";
        Salix::g_project_root_path = "After6447";
        CHECK(retained == std::filesystem::path("After6447"));
    }

    // Why: Multiple nested writes under the scoped guard must leave the original process-wide root restored after destruction.
    TEST_CASE("batch6447 guard restores nested scope root after multiple mutations") {
        const auto original = Salix::g_project_root_path;
        {
            Batch1647ProjectRootGuard guard;
            Salix::g_project_root_path = "One6447";
            Salix::g_project_root_path /= "Two6447";
            Salix::g_project_root_path.clear();
            Salix::g_project_root_path = "Final6447";
        }
        CHECK(Salix::g_project_root_path == original);
    }
}
