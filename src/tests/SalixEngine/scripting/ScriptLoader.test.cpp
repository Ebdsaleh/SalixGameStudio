// QA-006 MAINTAINER STATUS: PROVISIONAL - TO BE RE-WRITTEN once the scripting subsystem is actually engineered.
// This began as an exploratory Cereal/plug-in scripting idea, NOT a working Unity-style script serialization,
// deserialization, editor integration or game-logic lifecycle implementation. Preserve these historical tests
// as narrow API, failure-path and test-DLL smoke checks only; do not treat a successful fixture DLL startup
// as end-to-end gameplay scripting proof. Module ownership/unloading, script persistence and reload semantics
// remain to be designed, implemented and verified under a separately authorised development/test gate.
// QA-006: ScriptLoader exposes static DLL load and instance shutdown methods; negative cases exercise real Windows LoadLibrary/GetProcAddress failures with synthetic missing paths, not a mocked loader.
// The final Batch7376 cases load actual test DLL fixtures: one calls create_plugin/on_register_types/on_startup and updates the borrowed InitContext, another returns null safely.
// Loader plugin state is process-wide; successful startup does not imply the DLL handle is unloaded on shutdown. Keep test DLL availability and platform provenance separate from a comment-only review.
#include <doctest.h>
#include <Salix/scripting/ScriptLoader.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <string>
#include <type_traits>
#include <utility>

TEST_SUITE("Salix::scripting::ScriptLoaderBatch1647") {
    // QA-006 teaching: Default construction must be available even though library loading is a static operation.
    TEST_CASE("script loader remains default constructible without loading a plugin") {
        CHECK((std::is_default_constructible_v<Salix::ScriptLoader>));
    }

    // QA-006 teaching: A ScriptLoader object may be destroyed without acquiring or owning any plugin library.
    TEST_CASE("script loader remains destructible without explicit plugin ownership") {
        CHECK((std::is_destructible_v<Salix::ScriptLoader>));
    }

    // QA-006 teaching: load_script_library returns bool so callers can reject failed dynamic library or export lookup.
    TEST_CASE("script loader load operation retains boolean result contract") {
        using Return = decltype(Salix::ScriptLoader::load_script_library(
            std::declval<const std::string&>(),
            std::declval<Salix::InitContext&>()));
        CHECK((std::is_same_v<Return, bool>));
    }

    // QA-006 teaching: shutdown_plugin returns void and performs optional lifecycle cleanup rather than reporting a load result.
    TEST_CASE("script loader shutdown operation retains void lifecycle contract") {
        using Return = decltype(std::declval<Salix::ScriptLoader&>().shutdown_plugin());
        CHECK((std::is_same_v<Return, void>));
    }

    // QA-006 teaching: Shutdown before any successful plugin creation cannot dereference a global null plugin pointer.
    TEST_CASE("script loader shutdown is safe before any plugin library was loaded") {
        Salix::ScriptLoader loader;
        loader.shutdown_plugin();
        CHECK(true);
    }

    // QA-006 teaching: Repeated shutdown when no plugin was loaded must be harmless and idempotent.
    TEST_CASE("script loader repeated shutdown remains safe with no loaded plugin") {
        Salix::ScriptLoader loader;
        loader.shutdown_plugin();
        loader.shutdown_plugin();
        loader.shutdown_plugin();
        CHECK(true);
    }

    // QA-006 teaching: An empty library path fails Windows loader lookup rather than constructing an uninitialized plugin.
    TEST_CASE("script loader rejects empty library path") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("", context));
    }

    // QA-006 teaching: A uniquely nonexistent relative DLL fails without guessing a replacement script path.
    TEST_CASE("script loader rejects a uniquely missing relative DLL") {
        Salix::InitContext context{};
        const std::string path = "__salix_batch1647_missing_plugin_7f92a.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(path, context));
    }

    // QA-006 teaching: Failed load must not rewrite caller-owned InitContext DPI, mode or project-DLL metadata.
    TEST_CASE("script loader failed load leaves supplied initialization context unchanged") {
        Salix::InitContext context{};
        context.dpi_scale = 2.25f;
        context.engine_mode = Salix::EngineMode::Debug;
        context.project_dll_path = "Before/Failure.dll";

        const auto before_path = context.project_dll_path;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__salix_batch1647_missing_directory__/missing_plugin.dll", context));

        CHECK(context.dpi_scale == doctest::Approx(2.25f));
        CHECK(context.engine_mode == Salix::EngineMode::Debug);
        CHECK(context.project_dll_path == before_path);
    }

    // QA-006 teaching: After a load failure, shutdown remains safe and a later attempt is not blocked by stale plugin state.
    TEST_CASE("script loader failure keeps no plugin shutdown path safe for subsequent attempts") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__salix_batch1647_missing_plugin_first__.dll", context));
        loader.shutdown_plugin();
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__salix_batch1647_missing_plugin_second__.dll", context));
        loader.shutdown_plugin();
    }
}

TEST_SUITE("Salix::scripting::ScriptLoaderBatch2447") {
    // QA-006 teaching: An existing Windows system DLL without create_plugin cannot be treated as a Salix plugin merely because LoadLibrary succeeds.
    TEST_CASE("batch2447 existing system DLL without create_plugin export is rejected") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("kernel32.dll", context));
    }

    // QA-006 teaching: A second existing DLL with no factory export must also fail the explicit create_plugin contract.
    TEST_CASE("batch2447 second existing system DLL without plugin export is rejected") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("user32.dll", context));
    }

    // QA-006 teaching: Failure during export lookup must not modify the supplied initialization context.
    TEST_CASE("batch2447 missing create_plugin export leaves supplied context untouched") {
        Salix::InitContext context{};
        context.dpi_scale = 3.5f;
        context.engine_mode = Salix::EngineMode::Options;
        context.project_dll_path = "Before2447.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("kernel32.dll", context));
        CHECK(context.dpi_scale == doctest::Approx(3.5f));
        CHECK(context.engine_mode == Salix::EngineMode::Options);
        CHECK(context.project_dll_path == "Before2447.dll");
    }

    // QA-006 teaching: Shutdown after a valid DLL but missing export must not call nonexistent plugin lifecycle hooks.
    TEST_CASE("batch2447 shutdown remains safe after existing DLL lacks plugin export") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("kernel32.dll", context));
        CHECK_NOTHROW(loader.shutdown_plugin());
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: A missing DLL path containing spaces must be forwarded as a path and fail safely without mutating context.
    TEST_CASE("batch2447 missing path containing spaces is rejected without context mutation") {
        Salix::InitContext context{};
        context.project_dll_path = "Stable2447.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch2447 missing directory__/missing plugin.dll", context));
        CHECK(context.project_dll_path == "Stable2447.dll");
    }

    // QA-006 teaching: An extensionless missing path is not a reason to invent or load a different library.
    TEST_CASE("batch2447 missing library without extension is rejected") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch2447_missing_library_no_extension__", context));
    }

    // QA-006 teaching: Repeated missing-load attempts must not leave a false-positive loaded-plugin pointer.
    TEST_CASE("batch2447 repeated missing-library failures keep shutdown path harmless") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch2447_missing_a__.dll", context));
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch2447_missing_b__.dll", context));
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: Failed DLL loads preserve distinct selected EngineMode values, not reset them to Launch.
    TEST_CASE("batch2447 failed loads preserve all selected initialization enum modes") {
        Salix::InitContext context{};
        context.engine_mode = Salix::EngineMode::Game;
        context.renderer_type = Salix::RendererType::OpenGL;
        context.gui_type = Salix::GuiType::ImGui;
        context.timer_type = Salix::TimerType::Chrono;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch2447_missing_modes__.dll", context));
        CHECK(context.engine_mode == Salix::EngineMode::Game);
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.gui_type == Salix::GuiType::ImGui);
        CHECK(context.timer_type == Salix::TimerType::Chrono);
    }

    // QA-006 teaching: Borrowed engine/assets/renderer service pointers inside InitContext are unchanged by failing export resolution.
    TEST_CASE("batch2447 failed export lookup preserves nonowning service pointers") {
        Salix::InitContext context{};
        context.engine = reinterpret_cast<Salix::EngineInterface*>(static_cast<std::uintptr_t>(0x2447));
        auto* before = context.engine;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("kernel32.dll", context));
        CHECK(context.engine == before);
    }

    // QA-006 teaching: Independent ScriptLoader instances share process-level plugin state and can both shutdown safely after failure.
    TEST_CASE("batch2447 independent loader objects can safely clean up after shared failed load state") {
        Salix::InitContext context{};
        Salix::ScriptLoader first;
        Salix::ScriptLoader second;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch2447_shared_failure__.dll", context));
        CHECK_NOTHROW(first.shutdown_plugin());
        CHECK_NOTHROW(second.shutdown_plugin());
    }
}

TEST_SUITE("Salix::scripting::ScriptLoaderBatch5347") {
    // QA-006 teaching: Another empty-path attempt must still reject cleanly in a fresh negative suite.
    TEST_CASE("batch5347 empty library path remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("", context));
    }

    // QA-006 teaching: Missing relative filename does not create a replacement DLL or advance plugin lifecycle.
    TEST_CASE("batch5347 uniquely missing relative DLL remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_relative__.dll", context));
    }

    // QA-006 teaching: A path with spaces is a literal DLL path; no shell tokenization is performed.
    TEST_CASE("batch5347 missing path containing spaces remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch5347 missing directory__/missing plugin.dll", context));
    }

    // QA-006 teaching: Extensionless missing path remains a controlled failure, not a fallback to another extension.
    TEST_CASE("batch5347 extensionless missing library remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_extensionless__", context));
    }

    // QA-006 teaching: Different nonexistent paths fail independently; errors must not cache a successful result.
    TEST_CASE("batch5347 repeated distinct missing loads remain independent failures") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_a__.dll", context));
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_b__.dll", context));
    }

    // QA-006 teaching: Failure must preserve DPI and project plugin path even when unusual values were set.
    TEST_CASE("batch5347 failed load preserves DPI and project DLL path") {
        Salix::InitContext context{};
        context.dpi_scale = 5.347f;
        context.project_dll_path = "Stable5347.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_context__.dll", context));
        CHECK(context.dpi_scale == doctest::Approx(5.347f));
        CHECK(context.project_dll_path == "Stable5347.dll");
    }

    // QA-006 teaching: Renderer, GUI and timer mode fields remain caller-owned across a rejected library load.
    TEST_CASE("batch5347 failed load preserves selected engine and backend modes") {
        Salix::InitContext context{};
        context.engine_mode = Salix::EngineMode::Debug;
        context.renderer_type = Salix::RendererType::OpenGL;
        context.gui_type = Salix::GuiType::None;
        context.timer_type = Salix::TimerType::Chrono;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_modes__.dll", context));
        CHECK(context.engine_mode == Salix::EngineMode::Debug);
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.gui_type == Salix::GuiType::None);
        CHECK(context.timer_type == Salix::TimerType::Chrono);
    }

    // QA-006 teaching: An unloaded ScriptLoader may be shut down after a failed attempt without accessing stale exports.
    TEST_CASE("batch5347 shutdown remains harmless after failed load") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_missing_shutdown__.dll", context));
        CHECK_NOTHROW(loader.shutdown_plugin());
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: Two loader objects may perform shutdown after one shared failed operation, without double deletion.
    TEST_CASE("batch5347 independent loader objects can both shut down after shared failure") {
        Salix::InitContext context{};
        Salix::ScriptLoader first, second;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5347_shared_missing__.dll", context));
        CHECK_NOTHROW(first.shutdown_plugin());
        CHECK_NOTHROW(second.shutdown_plugin());
    }

    // QA-006 teaching: The same nonexistent DLL must remain nonexistent across a shutdown boundary.
    TEST_CASE("batch5347 repeated same missing path remains false across shutdown boundary") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        const std::string path = "__batch5347_repeat_missing__.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(path, context));
        loader.shutdown_plugin();
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(path, context));
        loader.shutdown_plugin();
    }
}

TEST_SUITE("Salix::scripting::ScriptLoaderBatch5847") {
    // QA-006 teaching: Empty library path continues to fail while leaving no plugin to clean up.
    TEST_CASE("batch5847 empty path remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("", context));
    }

    // QA-006 teaching: Another uniquely missing relative DLL must not create process-wide loaded state.
    TEST_CASE("batch5847 unique missing relative DLL remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_missing_relative__.dll", context));
    }

    // QA-006 teaching: Missing nested DLL path fails rather than walking or creating directory structure.
    TEST_CASE("batch5847 missing nested DLL remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch5847_missing__/nested/plugin5847.dll", context));
    }

    // QA-006 teaching: Missing path containing spaces fails without interpreting spaces as multiple arguments.
    TEST_CASE("batch5847 missing path with spaces remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch5847 missing directory__/missing plugin.dll", context));
    }

    // QA-006 teaching: Extensionless unresolved name yields failure and must not be mapped to a valid DLL.
    TEST_CASE("batch5847 extensionless missing library remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_missing_extensionless__", context));
    }

    // QA-006 teaching: Failed loading leaves exact DPI and selected project DLL path values unchanged.
    TEST_CASE("batch5847 failed load preserves DPI and project path") {
        Salix::InitContext context{};
        context.dpi_scale = 5.847f;
        context.project_dll_path = "Stable5847.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_missing_context__.dll", context));
        CHECK(context.dpi_scale == doctest::Approx(5.847f));
        CHECK(context.project_dll_path == "Stable5847.dll");
    }

    // QA-006 teaching: Negative failure path cannot rewrite selected engine and renderer backend modes.
    TEST_CASE("batch5847 failed load preserves selected engine and backend modes") {
        Salix::InitContext context{};
        context.engine_mode = Salix::EngineMode::Game;
        context.renderer_type = Salix::RendererType::OpenGL;
        context.gui_type = Salix::GuiType::None;
        context.timer_type = Salix::TimerType::Chrono;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_missing_modes__.dll", context));
        CHECK(context.engine_mode == Salix::EngineMode::Game);
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.gui_type == Salix::GuiType::None);
        CHECK(context.timer_type == Salix::TimerType::Chrono);
    }

    // QA-006 teaching: Shutdown following missing-library failure remains safe when called repeatedly.
    TEST_CASE("batch5847 shutdown remains harmless after failed load") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_missing_shutdown__.dll", context));
        CHECK_NOTHROW(loader.shutdown_plugin());
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: Multiple loader instances can shutdown harmlessly after process-wide load failure.
    TEST_CASE("batch5847 independent loader objects remain harmless after shared failure") {
        Salix::InitContext context{};
        Salix::ScriptLoader first, second;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch5847_shared_missing__.dll", context));
        CHECK_NOTHROW(first.shutdown_plugin());
        CHECK_NOTHROW(second.shutdown_plugin());
    }

    // QA-006 teaching: Repeated attempt of the same missing library remains false before and after shutdown.
    TEST_CASE("batch5847 repeated same missing path remains false across shutdown boundary") {
        Salix::InitContext context{};
        Salix::ScriptLoader loader;
        const std::string path = "__batch5847_repeat_missing__.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(path, context));
        loader.shutdown_plugin();
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(path, context));
        loader.shutdown_plugin();
    }
}

TEST_SUITE("Salix::scripting::ScriptLoaderBatch6247") {
    // QA-006 teaching: Whitespace-only path does not resolve a real valid plugin; reject safely.
    TEST_CASE("batch6247 whitespace only path remains a safe failed load") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("   ", context));
    }

    // QA-006 teaching: Traversal-looking missing DLL path must fail without editing directories or normalizing to an alternate target.
    TEST_CASE("batch6247 missing parent traversal path remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch6247_missing__/../still_missing6247.dll", context));
    }

    // QA-006 teaching: Mixed slash styles in a missing DLL path must not cause unrelated plugin loading.
    TEST_CASE("batch6247 missing path with mixed separators remains false") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "__batch6247_missing__/nested\\plugin6247.dll", context));
    }

    // QA-006 teaching: Repeated empty load requests fail independently rather than preserving a previous success.
    TEST_CASE("batch6247 repeated empty path remains false across calls") {
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("", context));
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("", context));
    }

    // QA-006 teaching: Zero DPI and blank configured project path are retained on a failed load.
    TEST_CASE("batch6247 failed load preserves zero DPI and empty project path") {
        Salix::InitContext context{};
        context.dpi_scale = 0.0f;
        context.project_dll_path.clear();
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_zero__.dll", context));
        CHECK(context.dpi_scale == 0.0f);
        CHECK(context.project_dll_path.empty());
    }

    // QA-006 teaching: Negative DPI and explicit GUI/renderer mode values remain unchanged on lookup failure.
    TEST_CASE("batch6247 failed load preserves negative DPI and selected modes") {
        Salix::InitContext context{};
        context.dpi_scale = -6.247f;
        context.engine_mode = Salix::EngineMode::Editor;
        context.renderer_type = Salix::RendererType::None;
        context.gui_type = Salix::GuiType::None;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_negative__.dll", context));
        CHECK(context.dpi_scale == doctest::Approx(-6.247f));
        CHECK(context.engine_mode == Salix::EngineMode::Editor);
        CHECK(context.renderer_type == Salix::RendererType::None);
        CHECK(context.gui_type == Salix::GuiType::None);
    }

    // QA-006 teaching: Different InitContext instances remain distinct and keep their respective DPI/project metadata.
    TEST_CASE("batch6247 two independent contexts preserve their own metadata after failures") {
        Salix::InitContext first{};
        Salix::InitContext second{};
        first.dpi_scale = 6.247f;
        first.project_dll_path = "First6247.dll";
        second.dpi_scale = 4.726f;
        second.project_dll_path = "Second6247.dll";
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_first__.dll", first));
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_second__.dll", second));
        CHECK(first.project_dll_path == "First6247.dll");
        CHECK(second.project_dll_path == "Second6247.dll");
        CHECK(first.dpi_scale == doctest::Approx(6.247f));
        CHECK(second.dpi_scale == doctest::Approx(4.726f));
    }

    // QA-006 teaching: Shutdown both before and after a failed library lookup cannot crash or synthesize plugin ownership.
    TEST_CASE("batch6247 shutdown before and after failed load remains harmless") {
        Salix::ScriptLoader loader;
        Salix::InitContext context{};
        CHECK_NOTHROW(loader.shutdown_plugin());
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_shutdown__.dll", context));
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: Multiple instances may call shutdown around a shared failed load without double invoking plugin teardown.
    TEST_CASE("batch6247 several loader shutdowns remain harmless around shared failure") {
        Salix::ScriptLoader first, second, third;
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_shared__.dll", context));
        CHECK_NOTHROW(first.shutdown_plugin());
        CHECK_NOTHROW(second.shutdown_plugin());
        CHECK_NOTHROW(third.shutdown_plugin());
    }

    // QA-006 teaching: Distinct nonexistent DLL names remain rejected across explicit shutdown calls.
    TEST_CASE("batch6247 distinct missing paths remain false across shutdown boundary") {
        Salix::ScriptLoader loader;
        Salix::InitContext context{};
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_a__.dll", context));
        loader.shutdown_plugin();
        CHECK_FALSE(Salix::ScriptLoader::load_script_library("__batch6247_missing_b__.dll", context));
        loader.shutdown_plugin();
    }
}

TEST_SUITE("Salix::scripting::ScriptLoaderBatch7376") {
    // QA-006 teaching: Real Batch7376ScriptPlugin.dll exercises successful exported plugin creation and startup, proving the borrowed context receives the fixture DPI change before shutdown.
    TEST_CASE("batch7376 real test plugin reaches successful load and startup hook") {
        Salix::InitContext context{};
        context.dpi_scale = 1.0f;

        Salix::ScriptLoader loader;
        REQUIRE(Salix::ScriptLoader::load_script_library(
            "Batch7376ScriptPlugin.dll", context));

        CHECK(context.dpi_scale == doctest::Approx(73.76f));
        CHECK_NOTHROW(loader.shutdown_plugin());
    }

    // QA-006 teaching: Real Batch7376NullScriptPlugin.dll exports a factory returning null; the loader must report failure, preserve context and allow safe shutdown.
    TEST_CASE("batch7376 loaded library returning null plugin is rejected safely") {
        Salix::InitContext context{};
        context.dpi_scale = 6.247f;

        Salix::ScriptLoader loader;
        CHECK_FALSE(Salix::ScriptLoader::load_script_library(
            "Batch7376NullScriptPlugin.dll", context));

        CHECK(context.dpi_scale == doctest::Approx(6.247f));
        CHECK_NOTHROW(loader.shutdown_plugin());
    }
}
