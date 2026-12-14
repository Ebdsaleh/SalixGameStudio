// =================================================================================
// Filename:    src/Tests/SalixEngine/core/ApplicationConfig.test.cpp
// Description: Contains unit tests for the ApplicationConfig struct.
// ================================================================================= 

#include <doctest.h>
#include <Salix/core/ApplicationConfig.h>
#include <algorithm>
#include <limits>
#include <string>
#include <utility>
#include <vector>


// Test contract: ApplicationConfig is a nested value-type startup snapshot. The suite checks defaults, independent renderer/timer/state choices, GUI display tuning, copy/move behaviour and deliberately invalid boundary values. Storing a value is not the same as validating or launching that configuration.
TEST_SUITE("Salix::core::ApplicationConfig") {

    // Why: Default construction fixes window size/title, frame target and backend selectors before any Engine is created.
    TEST_CASE("default constructor initializes with correct default values") {
        // ARRANGE: Create a default-constructed config object/
        Salix::ApplicationConfig config;

        // ASSERT: Check that all members have the expected default values.
        // Check top-level ApplicationConfig members.
        CHECK(config.target_fps == 60);
        CHECK(config.renderer_type == Salix::RendererType::SDL);
        CHECK(config.initial_state == Salix::AppStateType::Launch);
        CHECK(config.gui_type == Salix::GuiType::ImGui);
        CHECK(config.timer_type == Salix::TimerType::SDL);

        // Check nested WindowConfig members
        CHECK(config.window_config.title == "SalixGameStudio");
        CHECK(config.window_config.width == 1280);
        CHECK(config.window_config.height == 720);

        // Check nested GuiSettings members
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.7f));
        CHECK(config.gui_settings.dialog_height_ratio == doctest::Approx(0.75f));
        CHECK(config.gui_settings.font_scaling == doctest::Approx(1.0f));
        CHECK(config.gui_settings.global_dpi_scaling == doctest::Approx(1.0f));
    }
}

// Window and GUI configuration value semantics (no OS windows opened).
TEST_SUITE("Salix::core::ApplicationConfigExtended") {
    // Why: Two freshly constructed configs own separate window titles; one editor's title change cannot affect another.
    TEST_CASE("application config fresh instances hold independent window title storage") {
        Salix::ApplicationConfig first, second;
        first.window_config.title = "Editor session";
        CHECK(first.window_config.title == "Editor session");
        CHECK(second.window_config.title == "SalixGameStudio");
    }

    // Why: Set width/height independently of renderer type; resolution is window configuration, not graphics backend selection.
    TEST_CASE("application config window dimensions can be configured independently of rendering mode") {
        Salix::ApplicationConfig config;
        config.window_config.width = 3840;
        config.window_config.height = 2160;
        CHECK(config.window_config.width == 3840);
        CHECK(config.window_config.height == 2160);
        CHECK(config.renderer_type == Salix::RendererType::SDL);
    }

    // Why: Copy construction must preserve window dimensions and GUI scale as value data, not reset nested settings.
    TEST_CASE("application config copy construction retains GUI scale and window dimensions") {
        Salix::ApplicationConfig config;
        config.window_config.title = "Inspection";
        config.window_config.width = 1600;
        config.gui_settings.font_scaling = 1.75f;
        const Salix::ApplicationConfig copied(config);
        CHECK(copied.window_config.title == "Inspection");
        CHECK(copied.window_config.width == 1600);
        CHECK(copied.gui_settings.font_scaling == doctest::Approx(1.75f));
    }

    // Why: After copying, mutating the new title must not alias the original std::string.
    TEST_CASE("application config copying a configuration never aliases its nested window title") {
        Salix::ApplicationConfig original;
        original.window_config.title = "Original";
        Salix::ApplicationConfig copy = original;
        copy.window_config.title = "Copy";
        CHECK(original.window_config.title == "Original");
        CHECK(copy.window_config.title == "Copy");
    }

    // Why: RendererType and GuiType may be configured separately; selecting OpenGL must not force ImGui.
    TEST_CASE("application config renderer and GUI preferences are independent choices") {
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::OpenGL;
        config.gui_type = Salix::GuiType::None;
        CHECK(config.renderer_type == Salix::RendererType::OpenGL);
        CHECK(config.gui_type == Salix::GuiType::None);
        CHECK(config.timer_type == Salix::TimerType::SDL);
    }

    // Why: Setting startup state to Editor does not rewrite the default frame target; app state and pacing are distinct.
    TEST_CASE("application config startup editor state does not implicitly alter target frame rate") {
        Salix::ApplicationConfig config;
        config.initial_state = Salix::AppStateType::Editor;
        CHECK(config.initial_state == Salix::AppStateType::Editor);
        CHECK(config.target_fps == 60);
        config.target_fps = 144;
        CHECK(config.initial_state == Salix::AppStateType::Editor);
        CHECK(config.target_fps == 144);
    }

    // Why: Changing the timer choice must preserve the requested Game state and renderer choice.
    TEST_CASE("application config timer mode switch retains renderer state and game startup") {
        Salix::ApplicationConfig config;
        config.initial_state = Salix::AppStateType::Game;
        config.renderer_type = Salix::RendererType::Vulkan;
        config.timer_type = Salix::TimerType::Chrono;
        CHECK(config.initial_state == Salix::AppStateType::Game);
        CHECK(config.renderer_type == Salix::RendererType::Vulkan);
        CHECK(config.timer_type == Salix::TimerType::Chrono);
    }

    // Why: Dialog width and height ratios are independent controls; one layout adjustment must not leak into the other.
    TEST_CASE("application config dialog width height ratios remain separately adjustable") {
        Salix::GuiSettings ui;
        ui.dialog_width_ratio = 0.45f;
        ui.dialog_height_ratio = 0.8f;
        CHECK(ui.dialog_width_ratio == doctest::Approx(0.45f));
        CHECK(ui.dialog_height_ratio == doctest::Approx(0.8f));
        CHECK(ui.font_scaling == doctest::Approx(1.f));
    }

    // Why: Global DPI scaling and font scaling are separate fields, allowing legible fonts without changing viewport density.
    TEST_CASE("application config DPI and font scales are independent configuration knobs") {
        Salix::ApplicationConfig config;
        config.gui_settings.global_dpi_scaling = 2.f;
        config.gui_settings.font_scaling = 1.25f;
        CHECK(config.gui_settings.global_dpi_scaling == doctest::Approx(2.f));
        CHECK(config.gui_settings.font_scaling == doctest::Approx(1.25f));
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.7f));
    }

    // Why: Assignment replaces the whole nested window/GUI configuration together with top-level backend fields.
    TEST_CASE("application config configuration assignment replaces full nested and top-level state") {
        Salix::ApplicationConfig saved;
        saved.window_config.title = "Recovered project";
        saved.window_config.width = 1024;
        saved.initial_state = Salix::AppStateType::Options;
        saved.renderer_type = Salix::RendererType::DirectX;
        saved.target_fps = 30;
        saved.gui_settings.global_dpi_scaling = 1.5f;
        Salix::ApplicationConfig restored;
        restored = saved;
        CHECK(restored.window_config.title == saved.window_config.title);
        CHECK(restored.window_config.width == 1024);
        CHECK(restored.initial_state == Salix::AppStateType::Options);
        CHECK(restored.renderer_type == Salix::RendererType::DirectX);
        CHECK(restored.target_fps == 30);
        CHECK(restored.gui_settings.global_dpi_scaling == doctest::Approx(1.5f));
    }
}


// Additional stable contracts for the 847+ coverage batch.
TEST_SUITE("Salix::core::ApplicationConfigBatch847") {
    // Why: Zero FPS is stored literally to represent an uncapped request; validation is not performed by this value type.
    TEST_CASE("application config zero target FPS leaves all backend selections untouched") {
        Salix::ApplicationConfig c; c.target_fps=0; CHECK(c.target_fps==0); CHECK(c.renderer_type==Salix::RendererType::SDL); CHECK(c.gui_type==Salix::GuiType::ImGui); CHECK(c.timer_type==Salix::TimerType::SDL);
    }

    // Why: Negative FPS remains representable while a previously selected Game startup state is preserved.
    TEST_CASE("application config negative target FPS is stored without mutating startup state") {
        Salix::ApplicationConfig c; c.initial_state=Salix::AppStateType::Game; c.target_fps=-1; CHECK(c.target_fps==-1); CHECK(c.initial_state==Salix::AppStateType::Game);
    }

    // Why: Zero-sized startup surfaces remain representable in window config, enabling boundary tests for later validation.
    TEST_CASE("window width and height can independently represent zero sized startup surfaces") {
        Salix::ApplicationConfig c; c.window_config.width=0; c.window_config.height=0; CHECK(c.window_config.width==0); CHECK(c.window_config.height==0); CHECK(c.window_config.title=="SalixGameStudio");
    }

    // Why: An empty or multiline title is retained without changing geometry; config storage must not silently sanitize content.
    TEST_CASE("window title supports empty and multiline values without altering dimensions") {
        Salix::ApplicationConfig c; c.window_config.width=640; c.window_config.height=480; c.window_config.title=""; CHECK(c.window_config.title.empty()); c.window_config.title="Line1\nLine2"; CHECK(c.window_config.title=="Line1\nLine2"); CHECK(c.window_config.width==640); CHECK(c.window_config.height==480);
    }

    // Why: Out-of-range dialog ratios remain intact so a consumer can diagnose or clamp them at the UI boundary.
    TEST_CASE("GUI ratios may be configured beyond unit range without cross modifying scales") {
        Salix::GuiSettings g; g.dialog_width_ratio=1.5f; g.dialog_height_ratio=-0.25f; CHECK(g.dialog_width_ratio==doctest::Approx(1.5f)); CHECK(g.dialog_height_ratio==doctest::Approx(-0.25f)); CHECK(g.font_scaling==doctest::Approx(1.f)); CHECK(g.global_dpi_scaling==doctest::Approx(1.f));
    }

    // Why: Zero and negative GUI scale assignments are preserved independently, exposing invalid inputs to downstream checks.
    TEST_CASE("GUI scaling values preserve zero and negative assignments independently") {
        Salix::GuiSettings g; g.font_scaling=0.f; g.global_dpi_scaling=-2.f; CHECK(g.font_scaling==0.f); CHECK(g.global_dpi_scaling==-2.f); CHECK(g.dialog_width_ratio==doctest::Approx(0.7f));
    }

    // Why: Copy assignment must replace both window dimensions and dialog ratio, not only the top-level configuration.
    TEST_CASE("copy assignment replaces every window dimension and GUI ratio") {
        Salix::ApplicationConfig a,b; a.window_config.width=333; a.window_config.height=777; a.gui_settings.dialog_width_ratio=0.2f; a.gui_settings.dialog_height_ratio=0.9f; b=a; CHECK(b.window_config.width==333); CHECK(b.window_config.height==777); CHECK(b.gui_settings.dialog_width_ratio==doctest::Approx(0.2f)); CHECK(b.gui_settings.dialog_height_ratio==doctest::Approx(0.9f));
    }

    // Why: Two copied GUI settings objects own separate mutable scale fields, preventing one editor session from changing another.
    TEST_CASE("mutating copied GUI settings never aliases the source configuration") {
        Salix::ApplicationConfig source; source.gui_settings.font_scaling=1.25f; Salix::ApplicationConfig copy=source; copy.gui_settings.font_scaling=3.f; copy.gui_settings.global_dpi_scaling=2.f; CHECK(source.gui_settings.font_scaling==doctest::Approx(1.25f)); CHECK(source.gui_settings.global_dpi_scaling==doctest::Approx(1.f));
    }

    // Why: Copying a config carries renderer, startup state, timer and GUI choices as a coherent snapshot.
    TEST_CASE("all top level enum selections survive copy construction together") {
        Salix::ApplicationConfig source; source.renderer_type=Salix::RendererType::OpenGL; source.initial_state=Salix::AppStateType::Options; source.gui_type=Salix::GuiType::None; source.timer_type=Salix::TimerType::Chrono; const Salix::ApplicationConfig copy(source); CHECK(copy.renderer_type==source.renderer_type); CHECK(copy.initial_state==source.initial_state); CHECK(copy.gui_type==source.gui_type); CHECK(copy.timer_type==source.timer_type);
    }

    // Why: Mutating one fresh configuration cannot affect the defaults of another independently constructed instance.
    TEST_CASE("fresh configuration remains unchanged after another instance is fully mutated") {
        Salix::ApplicationConfig a,b; a.window_config.title="Mutated"; a.window_config.width=1; a.window_config.height=2; a.target_fps=240; a.renderer_type=Salix::RendererType::OpenGL; a.initial_state=Salix::AppStateType::Editor; a.gui_type=Salix::GuiType::None; a.timer_type=Salix::TimerType::Chrono; CHECK(b.window_config.title=="SalixGameStudio"); CHECK(b.window_config.width==1280); CHECK(b.window_config.height==720); CHECK(b.target_fps==60); CHECK(b.renderer_type==Salix::RendererType::SDL);
    }
}

TEST_SUITE("Salix::core::ApplicationConfigClosure1747") {
    // Why: Changing renderer alone must not silently change timer, GUI or initial state selections.
    TEST_CASE("batch1747 application config changing renderer leaves other startup selections intact") {
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::OpenGL;
        CHECK(config.renderer_type == Salix::RendererType::OpenGL);
        CHECK(config.timer_type == Salix::TimerType::SDL);
        CHECK(config.gui_type == Salix::GuiType::ImGui);
        CHECK(config.initial_state == Salix::AppStateType::Launch);
        CHECK(config.target_fps == 60);
    }

    // Why: Changing initial state to Game retains the existing title and dimensions.
    TEST_CASE("batch1747 application config changing initial state does not rewrite window state") {
        Salix::ApplicationConfig config;
        config.window_config.title = "State Test";
        config.window_config.width = 1440;
        config.window_config.height = 900;
        config.initial_state = Salix::AppStateType::Game;
        CHECK(config.initial_state == Salix::AppStateType::Game);
        CHECK(config.window_config.title == "State Test");
        CHECK(config.window_config.width == 1440);
        CHECK(config.window_config.height == 900);
    }

    // Why: Integer FPS limits are stored exactly, even if they would be rejected by a running timer later.
    TEST_CASE("batch1747 application config stores signed FPS integer boundaries without hidden normalization") {
        Salix::ApplicationConfig low, high;
        low.target_fps = std::numeric_limits<int>::min();
        high.target_fps = std::numeric_limits<int>::max();
        CHECK(low.target_fps == std::numeric_limits<int>::min());
        CHECK(high.target_fps == std::numeric_limits<int>::max());
    }

    // Why: Self assignment leaves both nested window data and top-level backend selection unchanged.
    TEST_CASE("batch1747 application config self assignment preserves nested and top level state") {
        Salix::ApplicationConfig config;
        config.window_config.title = "Self";
        config.window_config.width = 333;
        config.gui_settings.dialog_width_ratio = 0.42f;
        config.renderer_type = Salix::RendererType::Vulkan;
        config = config;
        CHECK(config.window_config.title == "Self");
        CHECK(config.window_config.width == 333);
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.42f));
        CHECK(config.renderer_type == Salix::RendererType::Vulkan);
    }

    // Why: Move construction transfers all configured fields, including the nested title and geometry.
    TEST_CASE("batch1747 application config move construction transfers the complete configured value") {
        Salix::ApplicationConfig source;
        source.window_config.title = "Moved Config";
        source.window_config.width = 2560;
        source.window_config.height = 1080;
        source.target_fps = 144;
        source.gui_settings.font_scaling = 1.5f;
        Salix::ApplicationConfig moved(std::move(source));
        CHECK(moved.window_config.title == "Moved Config");
        CHECK(moved.window_config.width == 2560);
        CHECK(moved.window_config.height == 1080);
        CHECK(moved.target_fps == 144);
        CHECK(moved.gui_settings.font_scaling == doctest::Approx(1.5f));
    }

    // Why: Swapping two configs exchanges complete nested and top-level state, rather than exchanging only the window title.
    TEST_CASE("batch1747 application config swapping instances exchanges complete nested configuration") {
        Salix::ApplicationConfig first, second;
        first.window_config.title = "First";
        first.target_fps = 30;
        first.gui_settings.global_dpi_scaling = 1.25f;
        second.window_config.title = "Second";
        second.target_fps = 240;
        second.gui_settings.global_dpi_scaling = 2.0f;
        std::swap(first, second);
        CHECK(first.window_config.title == "Second");
        CHECK(first.target_fps == 240);
        CHECK(first.gui_settings.global_dpi_scaling == doctest::Approx(2.0f));
        CHECK(second.window_config.title == "First");
        CHECK(second.target_fps == 30);
    }

    // Why: Copying nested GuiSettings produces an independent editable value, including each dialog ratio.
    TEST_CASE("batch1747 application config nested GUI copies remain independently mutable") {
        Salix::ApplicationConfig original;
        original.gui_settings.dialog_width_ratio = 0.2f;
        original.gui_settings.dialog_height_ratio = 0.3f;
        Salix::ApplicationConfig copy = original;
        copy.gui_settings.dialog_width_ratio = 0.8f;
        copy.gui_settings.dialog_height_ratio = 0.9f;
        CHECK(original.gui_settings.dialog_width_ratio == doctest::Approx(0.2f));
        CHECK(original.gui_settings.dialog_height_ratio == doctest::Approx(0.3f));
        CHECK(copy.gui_settings.dialog_width_ratio == doctest::Approx(0.8f));
        CHECK(copy.gui_settings.dialog_height_ratio == doctest::Approx(0.9f));
    }

    // Why: std::string title length, including embedded NUL, survives copy; avoid treating titles as null-terminated bytes.
    TEST_CASE("batch1747 application config window title copy preserves embedded NUL bytes") {
        Salix::ApplicationConfig config;
        config.window_config.title = std::string("Salix\0Editor", 12);
        Salix::ApplicationConfig copy = config;
        CHECK(copy.window_config.title.size() == 12);
        CHECK(copy.window_config.title == config.window_config.title);
        CHECK(copy.window_config.title[5] == '\0');
    }

    // Why: A vector of config values keeps each element's title and settings separate under growth and storage.
    TEST_CASE("batch1747 application config vector storage preserves independent element values") {
        Salix::ApplicationConfig a, b;
        a.window_config.title = "A";
        a.target_fps = 30;
        b.window_config.title = "B";
        b.target_fps = 120;
        std::vector<Salix::ApplicationConfig> configs{a, b};
        REQUIRE(configs.size() == 2);
        configs[0].target_fps = 75;
        CHECK(configs[0].window_config.title == "A");
        CHECK(configs[0].target_fps == 75);
        CHECK(configs[1].window_config.title == "B");
        CHECK(configs[1].target_fps == 120);
    }

    // Why: Extreme finite font and DPI scales stay distinct; range enforcement belongs to rendering policy.
    TEST_CASE("batch1747 application config GUI scale fields remain independent at extreme finite values") {
        Salix::ApplicationConfig config;
        config.gui_settings.font_scaling = -1000.0f;
        config.gui_settings.global_dpi_scaling = 1000.0f;
        config.gui_settings.dialog_width_ratio = 0.0f;
        config.gui_settings.dialog_height_ratio = 2.0f;
        CHECK(config.gui_settings.font_scaling == doctest::Approx(-1000.0f));
        CHECK(config.gui_settings.global_dpi_scaling == doctest::Approx(1000.0f));
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.0f));
        CHECK(config.gui_settings.dialog_height_ratio == doctest::Approx(2.0f));
    }
}

TEST_SUITE("Salix::core::ApplicationConfigBatch6447") {
    // Why: Canonical default window title is SalixGameStudio with the established dimensions, independent of user overrides.
    TEST_CASE("batch6447 default window configuration remains canonical") {
        const Salix::ApplicationConfig config;
        CHECK(config.window_config.title == "SalixGameStudio");
        CHECK(config.window_config.width == 1280);
        CHECK(config.window_config.height == 720);
    }

    // Why: Canonical default dialog ratios and scale values provide predictable startup UI layout.
    TEST_CASE("batch6447 default GUI ratios and scales remain canonical") {
        const Salix::ApplicationConfig config;
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.7f));
        CHECK(config.gui_settings.dialog_height_ratio == doctest::Approx(0.75f));
        CHECK(config.gui_settings.font_scaling == doctest::Approx(1.0f));
        CHECK(config.gui_settings.global_dpi_scaling == doctest::Approx(1.0f));
    }

    // Why: Changing title does not rewrite renderer mode or initial state, protecting configuration separation.
    TEST_CASE("batch6447 changing window title leaves every top level mode untouched") {
        Salix::ApplicationConfig config;
        config.window_config.title = "Batch6447";
        CHECK(config.renderer_type == Salix::RendererType::SDL);
        CHECK(config.initial_state == Salix::AppStateType::Launch);
        CHECK(config.gui_type == Salix::GuiType::ImGui);
        CHECK(config.timer_type == Salix::TimerType::SDL);
    }

    // Why: Changing FPS does not affect nested GUI ratios, so timing tweaks cannot distort layout.
    TEST_CASE("batch6447 changing target FPS leaves nested GUI settings untouched") {
        Salix::ApplicationConfig config;
        config.target_fps = 6447;
        CHECK(config.gui_settings.dialog_width_ratio == doctest::Approx(0.7f));
        CHECK(config.gui_settings.dialog_height_ratio == doctest::Approx(0.75f));
        CHECK(config.gui_settings.font_scaling == doctest::Approx(1.0f));
        CHECK(config.gui_settings.global_dpi_scaling == doctest::Approx(1.0f));
    }

    // Why: All backend choices can coexist in one config snapshot without hidden cross-field normalization.
    TEST_CASE("batch6447 all backend selections may be configured simultaneously") {
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::Vulkan;
        config.initial_state = Salix::AppStateType::Game;
        config.gui_type = Salix::GuiType::None;
        config.timer_type = Salix::TimerType::Chrono;
        CHECK(config.renderer_type == Salix::RendererType::Vulkan);
        CHECK(config.initial_state == Salix::AppStateType::Game);
        CHECK(config.gui_type == Salix::GuiType::None);
        CHECK(config.timer_type == Salix::TimerType::Chrono);
    }

    // Why: Copying even zero dimensions and negative FPS preserves raw boundary values for downstream validation.
    TEST_CASE("batch6447 copy preserves zero dimensions and negative FPS") {
        Salix::ApplicationConfig source;
        source.window_config.width = 0;
        source.window_config.height = 0;
        source.target_fps = -6447;
        const Salix::ApplicationConfig copy = source;
        CHECK(copy.window_config.width == 0);
        CHECK(copy.window_config.height == 0);
        CHECK(copy.target_fps == -6447);
    }

    // Why: Changing a copied title cannot change the source's title; distinct string ownership matters at reload.
    TEST_CASE("batch6447 copied window title remains independently mutable") {
        Salix::ApplicationConfig source;
        source.window_config.title = "Source6447";
        Salix::ApplicationConfig copy = source;
        copy.window_config.title = "Copy6447";
        CHECK(source.window_config.title == "Source6447");
        CHECK(copy.window_config.title == "Copy6447");
    }

    // Why: GUI scale edits to a copied object must not propagate to the original configuration.
    TEST_CASE("batch6447 copied GUI settings remain independently mutable") {
        Salix::ApplicationConfig source;
        source.gui_settings.font_scaling = 1.25f;
        Salix::ApplicationConfig copy = source;
        copy.gui_settings.font_scaling = 2.5f;
        CHECK(source.gui_settings.font_scaling == doctest::Approx(1.25f));
        CHECK(copy.gui_settings.font_scaling == doctest::Approx(2.5f));
    }

    // Why: Whole-object assignment replaces nested window data and target FPS as one coherent value.
    TEST_CASE("batch6447 assignment replaces nested and top level values together") {
        Salix::ApplicationConfig source;
        source.window_config.title = "Assigned6447";
        source.target_fps = 144;
        source.renderer_type = Salix::RendererType::OpenGL;
        source.gui_settings.global_dpi_scaling = 1.75f;
        Salix::ApplicationConfig destination;
        destination = source;
        CHECK(destination.window_config.title == "Assigned6447");
        CHECK(destination.target_fps == 144);
        CHECK(destination.renderer_type == Salix::RendererType::OpenGL);
        CHECK(destination.gui_settings.global_dpi_scaling == doctest::Approx(1.75f));
    }

    // Why: Independent default-constructed configs must never share title storage; mutating one is isolated from another.
    TEST_CASE("batch6447 separate fresh configs never share nested title storage") {
        Salix::ApplicationConfig first;
        Salix::ApplicationConfig second;
        first.window_config.title = "First6447";
        CHECK(second.window_config.title == "SalixGameStudio");
        CHECK(first.window_config.title != second.window_config.title);
    }
}
