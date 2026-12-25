// QA-006 suite contract: Entry resets transition flags and installs callback lifetime; first update creates/rebinds dialog UI if GUI exists. Cancellation/rejected targets retain interaction. Accepted absolute descriptor/authored Realm selections preflight Editor, runtime selections preflight Game; explicit targets are transient. on_exit expires retained callbacks. Remembered directory/preference data is separate from active project selection. Synthetic GUI callbacks are not physical picker tests.
#define IMGUI_DEFINE_MATH_OPERATORS
#include <doctest.h>
#include <Salix/states/LaunchState.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <Salix/gui/DialogBox.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/RealmFormat.h>
#include <Salix/input/ImGuiInputManager.h>
#include <Tests/SalixEngine/mocking/core/MockEngineInterface.h>
#include <Tests/SalixEngine/mocking/gui/MockIGui.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <SDL.h>
#include <cstdlib>
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>

namespace {

struct Batch7247ProjectRootGuard {
    std::filesystem::path previous = Salix::g_project_root_path;
    ~Batch7247ProjectRootGuard() { Salix::g_project_root_path = previous; }
};

struct Cri077p2OpenProject {
    std::filesystem::path root;
    Cri077p2OpenProject() {
        static std::atomic<unsigned> seq{0};
        do {root=std::filesystem::temp_directory_path()/("Salix Open 077p2 "+std::to_string(++seq));}
        while (!std::filesystem::create_directory(root));
        std::ofstream realm(root/"start.yaml");
        realm<<"Entities: []";
        realm.close();
        REQUIRE(realm.good());
    }
    ~Cri077p2OpenProject(){std::error_code ec;std::filesystem::remove_all(root,ec);}
    std::string descriptor(const std::string& name) {
        auto path=root/name;
        std::ofstream out(path);
        out<<"project_data:\n"
             "  project_name: Fixture\n"
             "  realms: [{name: Start, path: start.yaml}]\n"
             "  starting_realm: Start\n"
             "build_settings: {engine_version: '0.1.0', game_dll_name: NeverLoad.dll}\n";
        out.close();
        REQUIRE(out.good());
        return path.string();
    }
    std::string runtime_descriptor(const std::string& name) {
        std::ofstream out(root/"start.yaml");
        out<<R"({"value0":{"name":"Runtime","path":"Undefined","entities":[]}})";
        out.close(); REQUIRE(out.good());
        return descriptor(name);
    }
};

struct Batch7247ImGuiFrame {
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* previous_engine = Salix::ImGuiInputManager::get_context_for_testing();
    ImGuiContext* owned = ImGui::CreateContext();

    Batch7247ImGuiFrame() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(owned);
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        io.DeltaTime = 1.0f / 60.0f;
        if (io.Fonts->Fonts.empty()) {
            io.Fonts->AddFontDefault();
        }
        io.Fonts->Build();
    }

    ~Batch7247ImGuiFrame() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(previous_engine);
        ImGui::DestroyContext(owned);
        ImGui::SetCurrentContext(previous);
    }

    template<typename Fn>
    void run(Fn&& fn) {
        ImGui::SetCurrentContext(owned);
        ImGui::NewFrame();
        fn();
        ImGui::EndFrame();
    }

    template<typename Fn>
    bool activate_button(const char* window_name, const char* label, Fn&& fn) {
        // Prime the real state UI once so the named ImGui window exists.
        run(fn);

        ImGui::SetCurrentContext(owned);
        ImGuiWindow* window = ImGui::FindWindowByName(window_name);
        if (!window) {
            return false;
        }

        const ImGuiID id = window->GetID(label);
        if (id == 0) {
            return false;
        }

        // State tests own the response to ImGui::Button(), not SDL/backend
        // hit-testing. Use Dear ImGui's programmatic activation path to make
        // the real button report pressed on the next frame.
        ImGui::ActivateItemByID(id);
        ImGui::NewFrame();
        fn();
        ImGui::EndFrame();
        return true;
    }
};

class Batch7247LaunchGui : public MockIGui {
public:
    Salix::DialogBox* create_dialog(
        std::string& key,
        std::string& title,
        Salix::DialogType type,
        bool overwrite) override {
        last_dialog_key = key;
        last_dialog_title = title;
        last_dialog_type = type;
        last_dialog_overwrite = overwrite;
        ++create_dialog_calls;

        auto dialog = std::make_unique<Salix::DialogBox>(key, title, type, overwrite);
        Salix::DialogBox* raw = dialog.get();
        dialogs[key] = std::move(dialog);
        return raw;
    }

    Salix::DialogBox* get_dialog(const std::string& key) override {
        auto it = dialogs.find(key);
        return it == dialogs.end() ? nullptr : it->second.get();
    }

    void display_dialogs() override {
        ++display_dialog_calls;
        if (!has_pending_result) {
            return;
        }

        auto it = dialogs.find(pending_key);
        const Salix::FileDialogResult result = pending_result;
        has_pending_result = false;
        pending_key.clear();

        if (it != dialogs.end()) {
            const auto& callback = it->second->get_callback();
            if (callback) {
                callback(result);
            }
        }
    }

    void queue_result(const std::string& key, const Salix::FileDialogResult& result) {
        pending_key = key;
        pending_result = result;
        has_pending_result = true;
    }

    std::unordered_map<std::string, std::unique_ptr<Salix::DialogBox>> dialogs;
    std::string pending_key;
    Salix::FileDialogResult pending_result{};
    bool has_pending_result = false;
};

Salix::InitContext batch7247_launch_context(
    MockEngineInterface& engine,
    Salix::IGui* gui = nullptr,
    Salix::ProjectManager* project_manager = nullptr,
    Salix::IRenderer* renderer = nullptr) {
    Salix::InitContext context{};
    context.engine = &engine;
    context.gui = gui;
    context.project_manager = project_manager;
    context.renderer = renderer;
    return context;
}

} // namespace

TEST_SUITE("Salix::states::LaunchStateBatch7247") {
    // QA-006 teaching: Entry creates a callback lifetime token and exit expires it; a retained callback must not act on a departed session, while reentry rebinds existing dialogs.
    // Observable (helper or smoke boundary): Construction/destruction smoke probe ends in CHECK(true); it contains no state or lifecycle-result assertion.
    TEST_CASE("batch7247 launch state construction and destruction are safe") {
        Salix::LaunchState state;
        CHECK(true);
    }

    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.current_mode == Salix::EngineMode::Launch.
    TEST_CASE("batch7247 launch on enter sets engine launch mode with null GUI") {
        MockEngineInterface engine;
        Salix::LaunchState state;
        const auto context = batch7247_launch_context(engine);
        state.on_enter(context);
        CHECK(engine.current_mode == Salix::EngineMode::Launch);
        CHECK(engine.set_mode_calls == 1);
    }

    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.current_mode == Salix::EngineMode::Launch.
    TEST_CASE("batch7247 launch on enter accepts GUI context and sets mode once") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        const auto context = batch7247_launch_context(engine, &gui);
        state.on_enter(context);
        CHECK(engine.current_mode == Salix::EngineMode::Launch);
        CHECK(engine.set_mode_calls == 1);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_mode == Salix::EngineMode::Launch.
    TEST_CASE("batch7247 launch repeated on enter remains a valid mode transition") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        const auto context = batch7247_launch_context(engine, &gui);
        state.on_enter(context);
        state.on_enter(context);
        CHECK(engine.current_mode == Salix::EngineMode::Launch);
        CHECK(engine.set_mode_calls == 2);
    }

    // QA-006 teaching: Entry creates a callback lifetime token and exit expires it; a retained callback must not act on a departed session, while reentry rebinds existing dialogs.
    // Observable (CHECK_NOTHROW): state.on_exit().
    TEST_CASE("batch7247 launch on exit is safe without renderer") {
        MockEngineInterface engine;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine));
        CHECK_NOTHROW(state.on_exit());
    }

    // QA-006 teaching: Entry creates a callback lifetime token and exit expires it; a retained callback must not act on a departed session, while reentry rebinds existing dialogs.
    // Observable (CHECK_NOTHROW): state.on_exit().
    TEST_CASE("batch7247 launch on exit is safe with renderer in context") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        MockIRenderer renderer;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, nullptr, &renderer));
        CHECK_NOTHROW(state.on_exit());
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.create_dialog_calls == 3.
    TEST_CASE("batch7247 first GUI update creates exactly three launcher dialogs") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.create_dialog_calls == 3);
        CHECK(gui.dialogs.size() == 3);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.create_dialog_calls == 3.
    TEST_CASE("batch7247 subsequent GUI update does not recreate launcher dialogs") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        frame.run([&] { state.update(1.0f); });
        CHECK(gui.create_dialog_calls == 3);
        CHECK(gui.display_dialog_calls == 2);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): dialog->get_title() == "Create New Project".
    TEST_CASE("batch7247 launcher new project dialog has canonical save semantics") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseNewProjectLocation");
        REQUIRE(dialog != nullptr);
        CHECK(dialog->get_title() == "Create New Project");
        CHECK(dialog->get_type() == Salix::DialogType::File);
        CHECK(dialog->get_filters().find(".salixproj") != std::string::npos);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): dialog->get_title() == "Open An Existing Project".
    TEST_CASE("batch7247 launcher open project dialog has canonical load semantics") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseExistingProject");
        REQUIRE(dialog != nullptr);
        CHECK(dialog->get_title() == "Open An Existing Project");
        CHECK(dialog->get_filters().find(".salixproj") != std::string::npos);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): dialog->get_title() == "Run An Existing Project".
    TEST_CASE("batch7247 launcher run project dialog has canonical load semantics") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseExistingProjectToRun");
        REQUIRE(dialog != nullptr);
        CHECK(dialog->get_title() == "Run An Existing Project");
        CHECK(dialog->get_filters().find(".salixproj") != std::string::npos);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 canceled new project callback leaves state unchanged") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        Salix::FileDialogResult result{};
        gui.queue_result("ChooseNewProjectLocation", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 1.
    TEST_CASE("batch7247 accepted new project callback switches to editor") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Batch7247ProjectRootGuard guard;
        Salix::ProjectManager projects;
        Cri077p2OpenProject fixture;
        const auto parent=fixture.root/"New Project";
        REQUIRE(std::filesystem::create_directory(parent));
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        result.file_path_name=(parent/"New Project.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 1);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
        CHECK(std::filesystem::path(projects.get_project_to_load())==parent/"New Project.salixproj");
        CHECK(std::filesystem::is_regular_file(parent/"Assets/Realms/Main.yaml"));
        CHECK(std::filesystem::is_regular_file(parent/"New Project.salixproj"));
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 canceled open project callback leaves manager selection untouched") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("Before7247.salixproj");
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        gui.queue_result("ChooseExistingProject", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 0);
        CHECK(projects.get_project_to_load() == "Before7247.salixproj");
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): projects.get_project_to_load() == result.file_path_name.
    TEST_CASE("batch7247 accepted open project callback stores exact selection and switches editor") {
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.descriptor("Game.salixproj");
        result.file_name = "Game.salixproj";
        result.folder_path = project.root.string();
        gui.queue_result("ChooseExistingProject", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == result.file_path_name);
        CHECK(projects.get_loaded_project_directory() == result.folder_path);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 canceled run project callback leaves state unchanged") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        Salix::FileDialogResult result{};
        gui.queue_result("ChooseExistingProjectToRun", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls == 1.
    TEST_CASE("batch7247 accepted run project callback switches to game") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.runtime_descriptor("Run Game.salixproj");
        gui.queue_result("ChooseExistingProjectToRun", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 1);
        CHECK(engine.current_state == Salix::AppStateType::Game);
        CHECK(std::filesystem::path(projects.get_project_to_load()) == std::filesystem::path(result.file_path_name));
        CHECK(std::filesystem::path(projects.get_loaded_project_directory()) == project.root);
    }

    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): gui.render_calls == 0.
    TEST_CASE("batch7247 render with null renderer leaves GUI render untouched") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        state.render(nullptr);
        CHECK(gui.render_calls == 0);
        CHECK(gui.platform_window_calls == 0);
    }

    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): gui.render_calls == 1.
    TEST_CASE("batch7247 render with mock renderer delegates both GUI render phases") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        MockIRenderer renderer;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        state.render(&renderer);
        CHECK(gui.render_calls == 1);
        CHECK(gui.platform_window_calls == 1);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.show_dialog_calls == 1.
    TEST_CASE("batch7247 new project launcher button requests matching dialog") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "New Project", [&] { state.update(0.0f); }));
        CHECK(gui.show_dialog_calls == 1);
        CHECK(gui.last_dialog_key == "ChooseNewProjectLocation");
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.show_dialog_calls == 1.
    TEST_CASE("batch7247 open project launcher button requests matching dialog") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Open Project", [&] { state.update(0.0f); }));
        CHECK(gui.show_dialog_calls == 1);
        CHECK(gui.last_dialog_key == "ChooseExistingProject");
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): gui.show_dialog_calls == 1.
    TEST_CASE("batch7247 run project launcher button requests matching dialog") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Run Project", [&] { state.update(0.0f); }));
        CHECK(gui.show_dialog_calls == 1);
        CHECK(gui.last_dialog_key == "ChooseExistingProjectToRun");
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_state == Salix::AppStateType::Options.
    TEST_CASE("batch7247 options launcher button switches to options state") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Options", [&] { state.update(0.0f); }));
        CHECK(engine.current_state == Salix::AppStateType::Options);
        CHECK(engine.switch_state_calls == 1);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK_FALSE): engine.running.
    TEST_CASE("batch7247 quit launcher button stops engine") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Quit", [&] { state.update(0.0f); }));
        CHECK_FALSE(engine.running);
    }

    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 idle launcher update preserves engine running state") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(-7247.0f); });
        CHECK(engine.running);
        CHECK(engine.switch_state_calls == 0);
    }
}


TEST_SUITE("Salix::states::LaunchStateBatch7247Additional") {
    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): static_cast<bool>(gui.get_dialog("ChooseNewProjectLocation")->get_callback()).
    TEST_CASE("batch7247 all three launcher dialogs install callbacks") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        REQUIRE(gui.get_dialog("ChooseNewProjectLocation") != nullptr);
        REQUIRE(gui.get_dialog("ChooseExistingProject") != nullptr);
        REQUIRE(gui.get_dialog("ChooseExistingProjectToRun") != nullptr);
        CHECK(static_cast<bool>(gui.get_dialog("ChooseNewProjectLocation")->get_callback()));
        CHECK(static_cast<bool>(gui.get_dialog("ChooseExistingProject")->get_callback()));
        CHECK(static_cast<bool>(gui.get_dialog("ChooseExistingProjectToRun")->get_callback()));
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): (dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0.
    TEST_CASE("batch7247 new project dialog requests overwrite confirmation") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseNewProjectLocation");
        REQUIRE(dialog != nullptr);
        CHECK((dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): (dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0.
    TEST_CASE("batch7247 open project dialog does not request overwrite confirmation") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseExistingProject");
        REQUIRE(dialog != nullptr);
        CHECK((dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): (dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0.
    TEST_CASE("batch7247 run project dialog does not request overwrite confirmation") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        auto* dialog = gui.get_dialog("ChooseExistingProjectToRun");
        REQUIRE(dialog != nullptr);
        CHECK((dialog->get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.get_dialog("ChooseNewProjectLocation")->get_default_path() == ".".
    TEST_CASE("batch7247 launcher dialogs retain default dot path") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.get_dialog("ChooseNewProjectLocation")->get_default_path() == ".");
        CHECK(gui.get_dialog("ChooseExistingProject")->get_default_path() == ".");
        CHECK(gui.get_dialog("ChooseExistingProjectToRun")->get_default_path() == ".");
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.get_dialog("ChooseNewProjectLocation")->get_type() == Salix::DialogType::File.
    TEST_CASE("batch7247 all launcher dialogs are file dialogs") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.get_dialog("ChooseNewProjectLocation")->get_type() == Salix::DialogType::File);
        CHECK(gui.get_dialog("ChooseExistingProject")->get_type() == Salix::DialogType::File);
        CHECK(gui.get_dialog("ChooseExistingProjectToRun")->get_type() == Salix::DialogType::File);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.display_dialog_calls == 1.
    TEST_CASE("batch7247 one idle launcher update displays dialogs exactly once") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.display_dialog_calls == 1);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): gui.show_dialog_calls == 0.
    TEST_CASE("batch7247 idle launcher does not request any dialog to open") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.show_dialog_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 new project button request alone does not switch app state") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "New Project", [&] { state.update(0.0f); }));
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 open project button request alone does not switch app state") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Open Project", [&] { state.update(0.0f); }));
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 run project button request alone does not switch app state") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Run Project", [&] { state.update(0.0f); }));
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_state == Salix::AppStateType::Options.
    TEST_CASE("batch7247 options button transition keeps engine running") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Options", [&] { state.update(0.0f); }));
        CHECK(engine.running);
        CHECK(engine.current_state == Salix::AppStateType::Options);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 0.
    TEST_CASE("batch7247 quit button stops engine without state switch") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Quit", [&] { state.update(0.0f); }));
        CHECK_FALSE(engine.running);
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_mode == Salix::EngineMode::Launch.
    TEST_CASE("batch7247 quit button leaves launch mode unchanged") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!", "Quit", [&] { state.update(0.0f); }));
        CHECK(engine.current_mode == Salix::EngineMode::Launch);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_state == Salix::AppStateType::Editor.
    TEST_CASE("batch7247 accepted new project transition keeps engine running") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Batch7247ProjectRootGuard guard;
        Salix::ProjectManager projects;
        Cri077p2OpenProject fixture;
        const auto parent=fixture.root/"New Project";
        REQUIRE(std::filesystem::create_directory(parent));
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        result.file_path_name=(parent/"New Project.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.running);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.current_state == Salix::AppStateType::Editor.
    TEST_CASE("batch7247 accepted open project transition keeps engine running") {
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.descriptor("Open.salixproj");
        result.folder_path = project.root.string();
        gui.queue_result("ChooseExistingProject", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.running);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.current_state == Salix::AppStateType::Game.
    TEST_CASE("batch7247 accepted run project transition keeps engine running") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.runtime_descriptor("Run Game.salixproj");
        gui.queue_result("ChooseExistingProjectToRun", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.running);
        CHECK(engine.current_state == Salix::AppStateType::Game);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): projects.get_project_to_load() == result.file_path_name.
    TEST_CASE("batch7247 accepted open project preserves spaces in selection metadata") {
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.descriptor("My Game.salixproj");
        result.folder_path = project.root.string();
        gui.queue_result("ChooseExistingProject", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == result.file_path_name);
        CHECK(projects.get_loaded_project_directory() == result.folder_path);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): projects.get_project_to_load() == result.file_path_name.
    TEST_CASE("batch7247 accepted open project replaces prior pending selection") {
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("Old7247.salixproj");
        projects.set_loaded_project_directory("Old7247");
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        Cri077p2OpenProject project;
        result.file_path_name = project.descriptor("New7247.salixproj");
        result.folder_path = project.root.string();
        gui.queue_result("ChooseExistingProject", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == result.file_path_name);
        CHECK(projects.get_loaded_project_directory() == project.root.string());
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): projects.get_project_to_load() == "Keep7247.salixproj".
    TEST_CASE("batch7247 canceled open project preserves both prior selection fields") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("Keep7247.salixproj");
        projects.set_loaded_project_directory("KeepRoot7247");
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        gui.queue_result("ChooseExistingProject", Salix::FileDialogResult{});
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == "Keep7247.salixproj");
        CHECK(projects.get_loaded_project_directory() == "KeepRoot7247");
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): projects.get_project_to_load() == "KeepNew7247.salixproj".
    TEST_CASE("batch7247 empty accepted new project rejects transition and preserves selection") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("KeepNew7247.salixproj");
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        gui.queue_result("ChooseNewProjectLocation", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == "KeepNew7247.salixproj");
        CHECK(engine.switch_state_calls==0);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): projects.get_project_to_load() == "KeepRun7247.salixproj".
    TEST_CASE("batch7247 empty accepted run project preserves selection and rejects transition") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("KeepRun7247.salixproj");
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult result{};
        result.is_ok = true;
        gui.queue_result("ChooseExistingProjectToRun", result);
        frame.run([&] { state.update(0.0f); });
        CHECK(projects.get_project_to_load() == "KeepRun7247.salixproj");
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 1.
    TEST_CASE("batch7247 canceled then accepted new project yields only accepted transition") {
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Batch7247ProjectRootGuard guard;
        Salix::ProjectManager projects;
        Cri077p2OpenProject fixture;
        const auto parent=fixture.root/"New Project";
        REQUIRE(std::filesystem::create_directory(parent));
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        gui.queue_result("ChooseNewProjectLocation", Salix::FileDialogResult{});
        frame.run([&] { state.update(0.0f); });
        Salix::FileDialogResult accepted{};
        accepted.is_ok = true;
        accepted.file_path_name=(parent/"New Project.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation", accepted);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 1);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls == 2.
    TEST_CASE("batch7247 sequential accepted run and new callbacks each transition once") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui, &projects));
        Salix::FileDialogResult accepted{};
        accepted.is_ok = true;
        Cri077p2OpenProject project;
        accepted.file_path_name = project.runtime_descriptor("Run Game.salixproj");
        gui.queue_result("ChooseExistingProjectToRun", accepted);
        frame.run([&] { state.update(0.0f); });
        const auto parent=project.root/"New";
        REQUIRE(std::filesystem::create_directory(parent));
        accepted.file_path_name=(parent/"New.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation", accepted);
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 2);
        CHECK(engine.current_state == Salix::AppStateType::Editor);
    }

    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): gui.render_calls == 2.
    TEST_CASE("batch7247 repeated mock renderer renders delegate GUI phases each time") {
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        MockIRenderer renderer;
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine, &gui));
        state.render(&renderer);
        state.render(&renderer);
        CHECK(gui.render_calls == 2);
        CHECK(gui.platform_window_calls == 2);
    }
}

namespace {
struct Batch7778LaunchGL {
    std::filesystem::path previous=std::filesystem::current_path();bool had=false;std::string old;bool sdl_ready=false;
    Salix::OpenGLRenderer renderer;MockICamera camera;bool ready=false;
    Batch7778LaunchGL(){
        auto p=std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();while(p.has_parent_path()&&!std::filesystem::exists(p/"Assets"/"Shaders"))p=p.parent_path();
        if(std::filesystem::exists(p/"Assets"/"Shaders"))std::filesystem::current_path(p);
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had=true;old=v;}SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);sdl_ready=SDL_Init(SDL_INIT_VIDEO)==0;if(!sdl_ready)return;
        Salix::WindowConfig wc;wc.title="Batch7778 Launch";wc.width=96;wc.height=64;ready=renderer.initialize(wc);if(ready)renderer.set_active_camera(&camera);
    }
    ~Batch7778LaunchGL(){renderer.shutdown();SDL_Quit();if(had)SDL_setenv("SDL_VIDEODRIVER",old.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");std::error_code ec;std::filesystem::current_path(previous,ec);}
};
}

TEST_SUITE("Salix::states::LaunchStateBatch7778") {
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): state.render(&gl.renderer).
    TEST_CASE("batch7778 launch render executes real OpenGL cube path") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));CHECK_NOTHROW(state.render(&gl.renderer)); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): gui.render_calls==1.
    TEST_CASE("batch7778 launch render with mock GUI delegates real OpenGL and GUI phases") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Batch7247LaunchGui gui;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK(gui.render_calls==1);CHECK(gui.platform_window_calls==1); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): state.render(&gl.renderer).
    TEST_CASE("batch7778 repeated real OpenGL launch render remains stable") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK_NOTHROW(state.render(&gl.renderer)); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): state.render(&gl.renderer).
    TEST_CASE("batch7778 launch render remains stable after OpenGL resize") { Batch7778LaunchGL gl;REQUIRE(gl.ready);gl.renderer.on_window_resize(80,50);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));CHECK_NOTHROW(state.render(&gl.renderer)); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): state.render(&gl.renderer).
    TEST_CASE("batch7778 launch render remains stable after line width change") { Batch7778LaunchGL gl;REQUIRE(gl.ready);gl.renderer.set_line_width(3.0f);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));CHECK_NOTHROW(state.render(&gl.renderer)); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): engine.current_mode==Salix::EngineMode::Launch.
    TEST_CASE("batch7778 launch render preserves launch mode with real OpenGL") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK(engine.current_mode==Salix::EngineMode::Launch); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): state.on_exit().
    TEST_CASE("batch7778 launch real OpenGL render followed by exit is safe") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK_NOTHROW(state.on_exit()); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK): engine.running.
    TEST_CASE("batch7778 launch real OpenGL render keeps engine running") { Batch7778LaunchGL gl;REQUIRE(gl.ready);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK(engine.running); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (REQUIRE): id!=0u.
    TEST_CASE("batch7778 launch real OpenGL render after framebuffer lifecycle remains safe") { Batch7778LaunchGL gl;REQUIRE(gl.ready);auto id=gl.renderer.create_framebuffer(24,24);REQUIRE(id!=0u);gl.renderer.delete_framebuffer(id);MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));CHECK_NOTHROW(state.render(&gl.renderer)); }
    // QA-006 teaching: Render delegates GUI phases only when renderer prerequisites exist. Probe counts record delegation rather than actual displayed pixels.
    // Observable (CHECK_NOTHROW): gl.renderer.end_frame().
    TEST_CASE("batch7778 launch real OpenGL render after frame begin remains safe") { Batch7778LaunchGL gl;REQUIRE(gl.ready);gl.renderer.begin_frame();MockEngineInterface engine;Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,nullptr,nullptr,&gl.renderer));state.render(&gl.renderer);CHECK_NOTHROW(gl.renderer.end_frame()); }
}

TEST_SUITE("CRI077p2a_Launch") {
    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Open Project rejects malformed selection without changing previous metadata or root") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        const auto before=Salix::g_project_root_path;
        Cri077p2OpenProject project;
        Salix::FileDialogResult result{};
        result.is_ok=true;
        result.file_path_name=project.descriptor("Bad.salixproj");
        {std::ofstream out(result.file_path_name);out<<"not a descriptor";}
        result.folder_path="UntrustedDialogFolder";
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        gui.queue_result("ChooseExistingProject",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);
        CHECK(projects.get_project_to_load()=="Previous.salixproj");
        CHECK(projects.get_loaded_project_directory()=="Previous");
        CHECK(Salix::g_project_root_path==before);
        CHECK(projects.get_active_project()==nullptr);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Open Project uses descriptor directory not dialog folder and never activates a Project") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Cri077p2OpenProject project;
        Salix::FileDialogResult result{};
        result.is_ok=true;
        result.file_path_name=project.descriptor("Moved.salixproj");
        result.folder_path="WrongFolder";
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        gui.queue_result("ChooseExistingProject",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(std::filesystem::path(projects.get_loaded_project_directory()).lexically_normal()==project.root.lexically_normal());
        CHECK(Salix::g_project_root_path.lexically_normal()==project.root.lexically_normal());
        CHECK(projects.get_active_project()==nullptr);
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Open Project refuses runtime Realm and missing project manager") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Batch7247LaunchGui gui;
        Salix::ProjectManager projects;
        Cri077p2OpenProject project;
        Salix::FileDialogResult result{};
        result.is_ok=true;
        result.file_path_name=project.descriptor("Runtime.salixproj");
        {std::ofstream out(project.root/"start.yaml");out<<R"({"value0":{"entities":[]}})";}
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        gui.queue_result("ChooseExistingProject",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);
        CHECK(projects.get_project_to_load().empty());
        // A new state registers its own dialogs; callbacks do not survive it.
        Salix::LaunchState no_manager;
        no_manager.on_enter(batch7247_launch_context(engine,&gui));
        gui.queue_result("ChooseExistingProject",result);
        frame.run([&]{no_manager.update(0);});
        CHECK(engine.switch_state_calls==0);
    }
}


TEST_SUITE("CRI077f2_Launch") {
    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Explicit runtime export selection requests Game without changing root or descriptor") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        auto descriptor=project.descriptor("Ghost.salixproj");
        {std::ofstream out(descriptor,std::ios::app);out<<"rendering_settings: {version: 1, intent: Planar2D, logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";}
        std::filesystem::create_directories(project.root/"Assets/Realms");
        {std::ofstream out(project.root/"Assets/Realms/Ghost runtime.json");out<<R"({"value0":{"name":"Ghost","path":"Undefined","entities":[]}})";}
        const auto root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        state.set_runtime_export_filename_for_testing("Ghost runtime.json");
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=descriptor;
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);CHECK(engine.current_state==Salix::AppStateType::Game);
        CHECK(projects.get_active_project()==nullptr);
        CHECK(std::filesystem::path(projects.get_project_to_load()).lexically_normal()==std::filesystem::path(descriptor).lexically_normal());
        CHECK(Salix::g_project_root_path==root);
        CHECK(projects.consume_runtime_export_filename()=="Ghost runtime.json");
        CHECK(projects.consume_runtime_export_filename().empty());
        CHECK(std::filesystem::is_regular_file(project.root/"start.yaml"));
    }
    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Invalid explicit export does not transition and normal selection clears override") {
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        auto descriptor=project.descriptor("Ghost.salixproj");
        {std::ofstream out(descriptor,std::ios::app);out<<"rendering_settings: {version: 1, intent: Planar2D, logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";}
        std::filesystem::create_directories(project.root/"Assets/Realms");
        {std::ofstream out(project.root/"Assets/Realms/Good.json");out<<R"({"value0":{"name":"Ghost","path":"Undefined","entities":[]}})";}
        std::string error;
        REQUIRE(projects.select_runtime_export(descriptor,"Good.json",error));
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=descriptor;
        for(const auto* filename:{"Missing.json","../start.yaml","NUL.json"}) {
            state.set_runtime_export_filename_for_testing(filename);
            gui.queue_result("ChooseExistingProjectToRun",result);
            frame.run([&]{state.update(0);});
            CHECK(engine.switch_state_calls==0);
        }
        // Explicitly clear the filename to request ordinary runtime startup.
        state.set_runtime_export_filename_for_testing("");
        {std::ofstream out(project.root/"start.yaml");out<<R"({"value0":{"name":"Runtime","path":"Undefined","entities":[]}})";}
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(projects.consume_runtime_export_filename().empty());
    }
}


TEST_SUITE("CRI077g1_Launch") {
    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Ghost manual workflow retains explicit filename after cancel and wrong descriptor selection") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        auto descriptor=project.descriptor("Ghost.salixproj");
        {std::ofstream out(descriptor,std::ios::app);out<<"rendering_settings: {version: 1, intent: Planar2D, logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";}
        std::filesystem::create_directories(project.root/"Assets/Realms");
        const auto artifact=project.root/"Assets/Realms/Ghost runtime.json";
        {std::ofstream out(artifact);out<<R"({"value0":{"name":"Ghost","path":"Undefined","entities":[]}})";}
        const auto root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        state.set_runtime_export_filename_for_testing("Ghost runtime.json");
        gui.queue_result("ChooseExistingProjectToRun",Salix::FileDialogResult{});
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);
        // A valid runtime envelope outside the owning Assets/Realms is still
        // an invalid direct selection. The in-project artifact is now supported.
        const auto outside=project.root/"Outside.json";
        std::filesystem::copy_file(artifact,outside);
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=outside.string();
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);
        CHECK(projects.get_project_to_load().empty());
        // Retry with the descriptor without retyping the filename.
        result.file_path_name=descriptor;
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Game);
        CHECK(projects.consume_runtime_export_filename()=="Ghost runtime.json");
        CHECK(projects.get_active_project()==nullptr);
        CHECK(Salix::g_project_root_path==root);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Ordinary launcher selection rejects authored starting Realm before leaving launcher") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        const auto root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=project.descriptor("Ghost.salixproj");
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);
        CHECK(projects.get_project_to_load()=="Previous.salixproj");
        CHECK(projects.get_loaded_project_directory()=="Previous");
        CHECK(projects.get_active_project()==nullptr);
        CHECK(Salix::g_project_root_path==root);
        result.file_path_name=project.runtime_descriptor("Ghost.salixproj");
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Game);
        CHECK(projects.consume_runtime_export_filename().empty());
    }
}


namespace {
struct Cri077g2RuntimeProject : Cri077p2OpenProject {
    std::filesystem::path descriptor_file,artifact;
    Cri077g2RuntimeProject() {
        descriptor_file=descriptor("Ghost.salixproj");
        {std::ofstream out(descriptor_file,std::ios::app);out<<"rendering_settings: {version: 1, intent: Planar2D, logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";out.close();REQUIRE(out.good());}
        std::filesystem::create_directories(root/"Assets/Realms");
        artifact=root/"Assets/Realms/Ghost retry.json";
        {std::ofstream out(artifact);out<<R"({"value0":{"name":"Ghost","path":"Undefined","entities":[]}})";out.close();REQUIRE(out.good());}
    }
};
}

TEST_SUITE("CRI077g2_Launch") {
    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Direct runtime JSON dialog selection resolves unique project and transient export") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077g2RuntimeProject project;
        const auto original_root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=project.artifact.string();
        gui.queue_result("ChooseExistingProjectToRun",result);
        frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Game);
        REQUIRE(gui.get_dialog("ChooseExistingProjectToRun"));
        CHECK(gui.get_dialog("ChooseExistingProjectToRun")->get_filters().find(".json")!=std::string::npos);
        CHECK(std::filesystem::path(projects.get_project_to_load())==std::filesystem::canonical(project.descriptor_file));
        CHECK(projects.consume_runtime_export_filename()=="Ghost retry.json");
        CHECK(projects.consume_runtime_export_filename().empty());
        CHECK(projects.get_active_project()==nullptr);
        CHECK(Salix::g_project_root_path==original_root);
    }

    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): error.find("Multiple")!=std::string::npos.
    TEST_CASE("Direct export rejects ambiguous or absent descriptor and supports explicit choice") {
        Batch7247ProjectRootGuard guard;
        Cri077g2RuntimeProject project;Salix::ProjectManager projects;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        std::string error;
        auto other=project.descriptor("Other.salixproj");
        CHECK_FALSE(projects.select_runtime_target(project.artifact.string(),"",error));
        CHECK(error.find("Multiple")!=std::string::npos);
        CHECK(projects.get_project_to_load()=="Previous.salixproj");
        CHECK(projects.get_loaded_project_directory()=="Previous");
        REQUIRE(projects.select_runtime_target(project.descriptor_file.string(),"Ghost retry.json",error));
        CHECK(std::filesystem::path(projects.get_project_to_load())==project.descriptor_file);
        std::filesystem::remove(other);
        std::filesystem::remove(project.descriptor_file);
        CHECK_FALSE(projects.select_runtime_target(project.artifact.string(),"",error));
        CHECK(error.find("No project descriptor")!=std::string::npos);
        CHECK(std::filesystem::path(projects.get_project_to_load())==project.descriptor_file);
        CHECK(projects.consume_runtime_export_filename()=="Ghost retry.json");
        CHECK(projects.get_active_project()==nullptr);
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): error.find("conflicts")!=std::string::npos.
    TEST_CASE("Direct runtime selection rejects invalid shape location and conflicting filename") {
        Cri077g2RuntimeProject project;Salix::ProjectManager projects;
        std::string error;
        const auto outside=project.root/"Outside.json";
        std::filesystem::copy_file(project.artifact,outside);
        const auto broken=project.artifact.parent_path()/"Broken.json";
        {std::ofstream out(broken);out<<R"({"value0":{"name":"Ghost"}})";}
        CHECK_FALSE(projects.select_runtime_target(outside.string(),"",error));
        CHECK_FALSE(projects.select_runtime_target(broken.string(),"",error));
        CHECK_FALSE(projects.select_runtime_target(project.artifact.string(),"Other.json",error));
        CHECK(error.find("conflicts")!=std::string::npos);
        CHECK_FALSE(projects.select_runtime_target("Ghost retry.json","",error));
        CHECK(projects.get_project_to_load().empty());
        CHECK(projects.consume_runtime_export_filename().empty());
        CHECK(projects.get_active_project()==nullptr);
        REQUIRE(projects.select_runtime_target(project.artifact.string(),"Ghost retry.json",error));
        CHECK(projects.consume_runtime_export_filename()=="Ghost retry.json");
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): gui.show_dialog_calls==0.
    TEST_CASE("Typed absolute runtime path runs without another file dialog") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077g2RuntimeProject project;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        state.set_launch_target_for_testing(project.artifact.string());
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Run Project",[&]{state.update(0);}));
        CHECK(gui.show_dialog_calls==0);
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Game);
        CHECK(projects.consume_runtime_export_filename()=="Ghost retry.json");
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): gui.show_dialog_calls==0.
    TEST_CASE("Typed JSON project descriptor opens authored project without another dialog") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        const auto descriptor=project.root/"Project.json";
        {std::ofstream out(descriptor);out<<R"({"project_data":{"project_path":"","project_file":"","project_name":"Fixture","realms":[{"name":"Start","path":"start.yaml"}],"starting_realm":"Start"},"build_settings":{"engine_version":"0.1.0","game_dll_name":"NeverLoad.dll"}})";out.close();REQUIRE(out.good());}
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        state.set_launch_target_for_testing(descriptor.string());
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{state.update(0);}));
        CHECK(gui.show_dialog_calls==0);
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(std::filesystem::path(projects.get_project_to_load())==descriptor);
        CHECK(Salix::g_project_root_path==project.root);
    }
}


TEST_SUITE("CRI077j_Launch") {
    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("New Project rejects missing manager and existing project before transitioning, then creates valid selection") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Cri077p2OpenProject fixture;
        const auto parent=fixture.root/"New Project";
        REQUIRE(std::filesystem::create_directory(parent));
        const auto descriptor=parent/"New Project.salixproj";
        const auto previous_root=Salix::g_project_root_path;
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=descriptor.string();
        {
            Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui));
            gui.queue_result("ChooseNewProjectLocation",result);frame.run([&]{state.update(0);});
            CHECK(engine.switch_state_calls==0);CHECK(std::filesystem::is_empty(parent));
        }
        // A fresh mock GUI owns fresh callbacks.
        Batch7247LaunchGui second_gui;Salix::ProjectManager projects;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&second_gui,&projects));
        {std::ofstream out(parent/"keep.txt");out<<"keep";}
        second_gui.queue_result("ChooseNewProjectLocation",result);frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);CHECK(projects.get_project_to_load()=="Previous.salixproj");
        CHECK(projects.get_loaded_project_directory()=="Previous");
        CHECK(Salix::g_project_root_path==previous_root);CHECK_FALSE(std::filesystem::exists(descriptor));
        REQUIRE(std::filesystem::remove(parent/"keep.txt"));
        second_gui.queue_result("ChooseNewProjectLocation",result);frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(std::filesystem::path(projects.get_project_to_load())==descriptor);
        CHECK(Salix::g_project_root_path==parent);CHECK(projects.get_active_project()==nullptr);
        Salix::ProjectConfig config;std::filesystem::path realm;std::string error;
        REQUIRE(Salix::read_editor_project_selection(descriptor,config,realm,error));
        CHECK(config.rendering_settings.intent==Salix::ProjectRenderingIntent::Planar2D);
        CHECK(realm==parent/"Assets/Realms/Main.yaml");
    }
}

TEST_SUITE("CRI077h3d4a_LaunchCallbacks") {
    // QA-006 teaching: Entry creates a callback lifetime token and exit expires it; a retained callback must not act on a departed session, while reentry rebinds existing dialogs.
    // Observable (CHECK): projects.get_project_to_load()=="Previous.salixproj".
    TEST_CASE("Retained launcher callbacks expire on exit and destruction; new entry rebinds existing dialogs") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Salix::ProjectManager projects;
        class ReusedGui : public Batch7247LaunchGui {
        public:
            Salix::DialogBox* create_dialog(std::string& key,std::string& title,
                Salix::DialogType type,bool overwrite) override {
                if (auto* existing=get_dialog(key)) return existing;
                return Batch7247LaunchGui::create_dialog(key,title,type,overwrite);
            }
        } gui;
        Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("Existing.salixproj");
        Cri077p2OpenProject runtime_project;
        Salix::FileDialogResult run{};run.is_ok=true;
        run.file_path_name=runtime_project.runtime_descriptor("Runtime.salixproj");
        const auto new_dir=project.root/"New";
        REQUIRE(std::filesystem::create_directory(new_dir));
        Salix::FileDialogResult open{};open.is_ok=true;open.file_path_name=descriptor;
        Salix::FileDialogResult create{};create.is_ok=true;
        create.file_path_name=(new_dir/"Never.salixproj").string();
        const auto previous_root=Salix::g_project_root_path;
        projects.set_project_to_load("Previous.salixproj");
        std::function<void(const Salix::FileDialogResult&)> old_open,old_new,old_run;
        {
            Salix::LaunchState first;first.on_enter(batch7247_launch_context(engine,&gui,&projects));
            frame.run([&]{first.update(0);});
            old_open=gui.get_dialog("ChooseExistingProject")->get_callback();
            old_new=gui.get_dialog("ChooseNewProjectLocation")->get_callback();
            old_run=gui.get_dialog("ChooseExistingProjectToRun")->get_callback();
            REQUIRE(old_open);REQUIRE(old_new);REQUIRE(old_run);
            first.on_exit();old_open(open);old_new(create);old_run(run);
            CHECK(projects.get_project_to_load()=="Previous.salixproj");
            CHECK(std::filesystem::is_empty(new_dir));CHECK(Salix::g_project_root_path==previous_root);
        }
        old_open(open);old_new(create);old_run(run);
        CHECK(projects.get_project_to_load()=="Previous.salixproj");CHECK(std::filesystem::is_empty(new_dir));
        Salix::LaunchState second;second.on_enter(batch7247_launch_context(engine,&gui,&projects));
        auto* existing=gui.get_dialog("ChooseExistingProject");REQUIRE(existing);
        frame.run([&]{second.update(0);});
        CHECK(gui.get_dialog("ChooseExistingProject")==existing);
        old_open(open);CHECK(projects.get_project_to_load()=="Previous.salixproj");
        gui.queue_result("ChooseExistingProject",open);
        frame.run([&]{second.update(0);});
        CHECK(engine.switch_state_calls==1);CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(std::filesystem::path(projects.get_project_to_load())==std::filesystem::path(descriptor));
        CHECK(Salix::g_project_root_path==project.root);
        auto fresh_callback=existing->get_callback();
        second.on_exit();projects.set_project_to_load("Retained.salixproj");
        fresh_callback(open);CHECK(projects.get_project_to_load()=="Retained.salixproj");
        std::function<void(const Salix::FileDialogResult&)> destroyed_callback;
        {
            Salix::LaunchState third;third.on_enter(batch7247_launch_context(engine,&gui,&projects));
            frame.run([&]{third.update(0);});
            destroyed_callback=gui.get_dialog("ChooseExistingProject")->get_callback();
            REQUIRE(destroyed_callback);
        } // Deliberately no explicit on_exit.
        destroyed_callback(open);
        CHECK(projects.get_project_to_load()=="Retained.salixproj");
    }
}

TEST_SUITE("CRI078a2b_ProjectBrowseDirectory") {
    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): gui.get_dialog("ChooseExistingProject")->get_default_path()==".".
    TEST_CASE("Fresh Launcher remembers last validated Editor project without retaining active selection") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;
        MockEngineInterface engine;
        Salix::ProjectManager projects;
        Cri077p2OpenProject first_project,second_project;
        const auto first=first_project.descriptor("First.salixproj");
        const auto second=second_project.descriptor("Second.salixproj");
        Batch7247LaunchGui gui;
        {
            Salix::LaunchState launch;
            launch.on_enter(batch7247_launch_context(engine,&gui,&projects));
            frame.run([&]{launch.update(0);});
            REQUIRE(gui.get_dialog("ChooseExistingProject"));
            CHECK(gui.get_dialog("ChooseExistingProject")->get_default_path()==".");
            Salix::FileDialogResult result{};
            result.is_ok=true;result.file_path_name=first;
            gui.queue_result("ChooseExistingProject",result);
            frame.run([&]{launch.update(0);});
            CHECK(engine.current_state==Salix::AppStateType::Editor);
            CHECK(projects.editor_project_browse_directory()==first_project.root.string());
            launch.on_exit();
        }
        // The real Engine's committed return clears these three fields.
        projects.set_project_to_load("");
        projects.set_loaded_project_directory("");
        Salix::g_project_root_path.clear();
        Salix::LaunchState next;
        next.on_enter(batch7247_launch_context(engine,&gui,&projects));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{next.update(0);}));
        auto* dialog=gui.get_dialog("ChooseExistingProject");REQUIRE(dialog);
        CHECK(dialog->get_default_path()==first_project.root.string());
        CHECK(dialog->get_config().path==first_project.root.string());
        CHECK(gui.last_dialog_key=="ChooseExistingProject");
        CHECK(projects.get_project_to_load().empty());
        CHECK(projects.get_loaded_project_directory().empty());
        CHECK(Salix::g_project_root_path.empty());
        Salix::FileDialogResult cancelled{};
        gui.queue_result("ChooseExistingProject",cancelled);
        frame.run([&]{next.update(0);});
        CHECK(projects.editor_project_browse_directory()==first_project.root.string());
        Salix::FileDialogResult rejected{};rejected.is_ok=true;
        rejected.file_path_name=(second_project.root/"Missing.salixproj").string();
        gui.queue_result("ChooseExistingProject",rejected);
        frame.run([&]{next.update(0);});
        CHECK(projects.editor_project_browse_directory()==first_project.root.string());
        CHECK(projects.get_project_to_load().empty());
        next.set_launch_target_for_testing(second);
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{next.update(0);}));
        CHECK(projects.get_project_to_load()==second);
        CHECK(projects.editor_project_browse_directory()==second_project.root.string());
        next.on_exit();
    }

    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): projects.editor_project_browse_directory()==folder.string().
    TEST_CASE("Missing remembered folder falls back on browse and independent manager starts fresh") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;
        Salix::ProjectManager projects;
        Cri077p2OpenProject project;
        const auto folder=project.root/"Browse";
        REQUIRE(std::filesystem::create_directory(folder));
        projects.remember_editor_project_directory(folder.string());
        projects.remember_editor_project_directory("relative");
        CHECK(projects.editor_project_browse_directory()==folder.string());
        Batch7247LaunchGui gui;
        Salix::LaunchState launch;
        launch.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{launch.update(0);});
        auto* dialog=gui.get_dialog("ChooseExistingProject");REQUIRE(dialog);
        CHECK(dialog->get_default_path()==folder.string());
        REQUIRE(std::filesystem::remove(folder));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{launch.update(0);}));
        CHECK(dialog->get_default_path()==".");
        CHECK(dialog->get_config().path==".");
        CHECK(projects.editor_project_browse_directory()==".");
        Salix::ProjectManager independent;
        CHECK(independent.editor_project_browse_directory()==".");
        CHECK(projects.get_project_to_load().empty());
        CHECK(projects.get_loaded_project_directory().empty());
        launch.on_exit();
    }
}

TEST_SUITE("CRI078b1_LaunchContinuation") {
    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Preselected Editor descriptor is consumed once and rejected continuation remains interactive") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Salix::ProjectManager projects;
        Batch7247LaunchGui gui;
        Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("Next.salixproj");
        Salix::LaunchState next(descriptor);
        next.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{next.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(projects.get_project_to_load()==descriptor);
        CHECK(next.initial_editor_project().empty());
        frame.run([&]{next.update(0);});
        CHECK(engine.switch_state_calls==1);
        next.on_exit();
        projects.set_project_to_load("");projects.set_loaded_project_directory("");
        Salix::g_project_root_path.clear();
        Salix::LaunchState rejected((project.root/"Missing.salixproj").string());
        rejected.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{rejected.update(0);});
        CHECK(rejected.initial_editor_project().empty());
        CHECK(engine.switch_state_calls==1);
        CHECK(projects.get_project_to_load().empty());
        CHECK(Salix::g_project_root_path.empty());
        rejected.set_launch_target_for_testing(descriptor);
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{rejected.update(0);}));
        CHECK(engine.switch_state_calls==2);
        CHECK(projects.get_project_to_load()==descriptor);
        rejected.on_exit();
    }
}

TEST_SUITE("CRI078b1b_ProjectNavigation") {
    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): gui.get_dialog("ChooseNewProjectLocation")->get_config().path==paths.projects_directory.string().
    TEST_CASE("Launcher buttons use default Projects and restored selection; cancel and invalid open do not persist") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;
        Cri077p2OpenProject storage,first;
        const auto docs=storage.root/"Documents";
        REQUIRE(std::filesystem::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,{});
        const auto preference=paths.preferences_directory/"ProjectNavigation.yaml";
        const auto descriptor=first.descriptor("First.salixproj");
        {
            Salix::ProjectManager projects(paths);Batch7247LaunchGui gui;
            Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
            REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","New Project",[&]{state.update(0);}));
            REQUIRE(gui.get_dialog("ChooseNewProjectLocation"));
            CHECK(gui.get_dialog("ChooseNewProjectLocation")->get_config().path==paths.projects_directory.string());
            REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{state.update(0);}));
            CHECK(gui.get_dialog("ChooseExistingProject")->get_config().path==paths.projects_directory.string());
            Salix::FileDialogResult canceled{};gui.queue_result("ChooseExistingProject",canceled);
            frame.run([&]{state.update(0);});CHECK_FALSE(std::filesystem::exists(preference));
            Salix::FileDialogResult invalid{};invalid.is_ok=true;
            invalid.file_path_name=(first.root/"Missing.salixproj").string();
            gui.queue_result("ChooseExistingProject",invalid);
            frame.run([&]{state.update(0);});CHECK_FALSE(std::filesystem::exists(preference));
            Salix::FileDialogResult selected{};selected.is_ok=true;selected.file_path_name=descriptor;
            gui.queue_result("ChooseExistingProject",selected);
            frame.run([&]{state.update(0);});
            REQUIRE(std::filesystem::is_regular_file(preference));CHECK(engine.switch_state_calls==1);
            state.on_exit();
        }
        Salix::ProjectManager restored(paths);Batch7247LaunchGui next_gui;
        Salix::LaunchState next;next.on_enter(batch7247_launch_context(engine,&next_gui,&restored));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{next.update(0);}));
        CHECK(next_gui.get_dialog("ChooseExistingProject")->get_config().path==first.root.string());
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","New Project",[&]{next.update(0);}));
        CHECK(next_gui.get_dialog("ChooseNewProjectLocation")->get_config().path==paths.projects_directory.string());
        CHECK(restored.get_project_to_load().empty());next.on_exit();
    }

    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("New Project preserves collection root, then persists a valid dedicated folder") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Cri077p2OpenProject storage;
        const auto docs=storage.root/"Documents";
        REQUIRE(std::filesystem::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,{});
        const auto preference=paths.preferences_directory/"ProjectNavigation.yaml";
        Salix::ProjectManager projects(paths);
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","New Project",[&]{state.update(0);}));
        Salix::FileDialogResult selected{};selected.is_ok=true;
        selected.file_path_name=(paths.projects_directory/"Never.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation",selected);frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==0);CHECK(std::filesystem::is_empty(paths.projects_directory));
        CHECK_FALSE(std::filesystem::exists(preference));
        const auto child=paths.projects_directory/"New Game";
        REQUIRE(std::filesystem::create_directory(child));
        selected.file_path_name=(child/"New Game.salixproj").string();
        gui.queue_result("ChooseNewProjectLocation",selected);frame.run([&]{state.update(0);});
        CHECK(engine.switch_state_calls==1);
        REQUIRE(std::filesystem::is_regular_file(child/"New Game.salixproj"));
        REQUIRE(std::filesystem::is_regular_file(preference));
        Salix::ProjectManager fresh(paths);
        CHECK(fresh.editor_project_browse_directory()==child.string());
        state.on_exit();
    }

}

TEST_SUITE("CRI078b1c_Preferences") {
    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Launcher Preferences opens read-only and actual checkbox saves deliberate changes") {
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Cri077p2OpenProject storage;
        const auto docs=storage.root/"Documents";REQUIRE(std::filesystem::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,{});
        Salix::ProjectManager projects(paths);
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Preferences",[&]{state.update(0);}));
        REQUIRE(ImGui::FindWindowByName("Preferences"));
        CHECK_FALSE(std::filesystem::exists(paths.preferences_directory));
        CHECK_FALSE(std::filesystem::exists(paths.projects_directory));
        CHECK(engine.switch_state_calls==0);
        REQUIRE(frame.activate_button("Preferences","Remember last project directory across restarts",[&]{state.update(0);}));
        CHECK_FALSE(projects.project_navigation_persistence_enabled());
        REQUIRE(std::filesystem::is_regular_file(paths.preferences_directory/"ProjectNavigation.yaml"));
        REQUIRE(frame.activate_button("Preferences","Remember last project directory across restarts",[&]{state.update(0);}));
        CHECK(projects.project_navigation_persistence_enabled());
        CHECK_FALSE(std::filesystem::exists(paths.projects_directory));
        CHECK(projects.workspace_persistence_enabled());
        REQUIRE(frame.activate_button("Preferences","Remember and restore workspace automatically",[&]{state.update(0);}));
        CHECK_FALSE(projects.workspace_persistence_enabled());
        REQUIRE(std::filesystem::is_regular_file(paths.preferences_directory/"WorkspacePreferences.yaml"));
        CHECK(projects.project_navigation_persistence_enabled());
        REQUIRE(frame.activate_button("Preferences","Remember and restore workspace automatically",[&]{state.update(0);}));
        CHECK(projects.workspace_persistence_enabled());
        REQUIRE(frame.activate_button("Preferences","Close",[&]{state.update(0);}));
        frame.run([&]{state.update(0);});
        CHECK_FALSE(ImGui::FindWindowByName("Preferences")->Active);
        state.on_exit();
    }
    // QA-006 teaching: Remembered editor directory and storage preference policy are separate from active project selection. Validated choices may persist; cancel/rejected paths must not silently rewrite preference data. Fixture storage is isolated.
    // Observable (CHECK): gui.get_dialog("ChooseExistingProject")->get_default_path()==paths.projects_directory.string().
    TEST_CASE("Launcher stale persisted directory uses Projects on actual button and cancel retains YAML") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Cri077p2OpenProject storage;
        const auto docs=storage.root/"Documents";REQUIRE(std::filesystem::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,{});
        const auto missing=storage.root/"Old Game";REQUIRE(std::filesystem::create_directory(missing));
        {Salix::ProjectManager initial(paths);initial.remember_editor_project_directory(missing.string());}
        const auto file=paths.preferences_directory/"ProjectNavigation.yaml";
        auto bytes=[&]{std::ifstream in(file,std::ios::binary);REQUIRE(in.is_open());
            return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());};
        const auto before=bytes();REQUIRE(std::filesystem::remove(missing));
        Salix::ProjectManager projects(paths);
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",[&]{state.update(0);}));
        REQUIRE(gui.get_dialog("ChooseExistingProject"));
        CHECK(gui.get_dialog("ChooseExistingProject")->get_default_path()==paths.projects_directory.string());
        Salix::FileDialogResult canceled{};gui.queue_result("ChooseExistingProject",canceled);
        frame.run([&]{state.update(0);});CHECK(bytes()==before);
        CHECK(engine.switch_state_calls==0);CHECK(projects.get_project_to_load().empty());
        state.on_exit();
    }
}

TEST_SUITE("CRI078c4_LaunchState") {
    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("One-shot external Realm selection opens owner and retains explicit target for Editor") {
        Batch7247ProjectRootGuard guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Salix::ProjectManager projects;
        Batch7247LaunchGui gui;
        Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("Owner.salixproj");
        std::filesystem::create_directories(project.root/"Assets/Realms");
        const auto target=project.root/"Assets/Realms/Other.yaml";
        {std::ofstream out(target);out<<"Entities: []";out.close();REQUIRE(out.good());}
        const auto actual=std::filesystem::canonical(target);
        Salix::LaunchState next(actual.string());
        next.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{next.update(0);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(std::filesystem::equivalent(projects.get_project_to_load(),descriptor));
        CHECK(projects.consume_editor_realm_target()==actual.string());
        CHECK(projects.consume_editor_realm_target().empty());
        CHECK(next.initial_editor_project().empty());
        frame.run([&]{next.update(0);});
        CHECK(engine.switch_state_calls==1);
        next.on_exit();
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Native YAML Realm typed into Open Project selects its owning project without rewriting sources") {
        namespace fs=std::filesystem;
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("TypedOwner.salixproj");
        REQUIRE(fs::create_directories(project.root/"Assets/Realms"));
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        std::string error;
        const auto native=Salix::encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Typed}\nEntities: []\n"),guid,error);
        REQUIRE(native.has_value());
        const auto file=project.root/"Assets/Realms/Typed.realmy";
        {std::ofstream out(file,std::ios::binary);out<<*native;out.close();REQUIRE(out.good());}
        const auto target=fs::canonical(file);
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        state.set_launch_target_for_testing(target.string());
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",
            [&]{state.update(0.0f);}));
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(fs::equivalent(projects.get_project_to_load(),descriptor));
        CHECK(projects.consume_editor_realm_target()==target.string());
        CHECK(projects.consume_editor_realm_target().empty());
        CHECK(projects.get_active_project()==nullptr);
        std::ifstream in(descriptor,std::ios::binary);
        std::string saved_descriptor(std::istreambuf_iterator<char>{in},std::istreambuf_iterator<char>{});
        CHECK(saved_descriptor.find("starting_realm: Start")!=std::string::npos);
        std::ifstream source(file,std::ios::binary);
        std::string saved_source(std::istreambuf_iterator<char>{source},std::istreambuf_iterator<char>{});
        CHECK(saved_source==*native);
        state.on_exit();
    }

    // QA-006 teaching: Selection preflights absolute project/Realm targets using the correct authored Editor or runtime Game route. Accepted target sets transient selection and transition; rejected/ambiguous input retains prior state. No source-format conversion is implied.
    // Observable (CHECK): engine.switch_state_calls==1.
    TEST_CASE("Native YAML Realm accepted from Open Project picker retains its path and original bytes") {
        namespace fs=std::filesystem;
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("BrowsedOwner.salixproj");
        REQUIRE(fs::create_directories(project.root/"Assets/Realms"));
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        std::string error;
        const auto native=Salix::encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Browsed}\nEntities: []\n"),guid,error);
        REQUIRE(native.has_value());
        const auto file=project.root/"Assets/Realms/Browsed.rlmy";
        {std::ofstream out(file,std::ios::binary);out<<*native;out.close();REQUIRE(out.good());}
        const auto target=fs::canonical(file);
        Salix::LaunchState state;
        state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{state.update(0.0f);});
        Salix::FileDialogResult selected{};
        selected.is_ok=true;
        selected.file_path_name=target.string();
        selected.folder_path="UntrustedDialogFolder";
        gui.queue_result("ChooseExistingProject",selected);
        frame.run([&]{state.update(0.0f);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(fs::equivalent(projects.get_project_to_load(),descriptor));
        CHECK(projects.consume_editor_realm_target()==target.string());
        CHECK(projects.consume_editor_realm_target().empty());
        // Windows may spell the same directory using long or 8.3 path components.
        // Test directory identity, not a particular textual spelling.
        CHECK(fs::equivalent(fs::path(projects.get_loaded_project_directory()),project.root));
        CHECK(fs::equivalent(Salix::g_project_root_path,project.root));
        std::ifstream source(file,std::ios::binary);
        std::string saved_source(std::istreambuf_iterator<char>{source},std::istreambuf_iterator<char>{});
        CHECK(saved_source==*native);
        state.on_exit();
    }

    // QA-006 teaching: Entry resets per-session state and sets Launch mode; GUI-less configuration skips dialog construction. Exit/destruction expire session interaction without requiring a working project.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Typed invalid or unowned native Realm is rejected without losing prior selection, then valid target works") {
        namespace fs=std::filesystem;
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("RecoverOwner.salixproj");
        REQUIRE(fs::create_directories(project.root/"Assets/Realms"));
        const auto malformed=project.root/"Assets/Realms/Invalid.realmy";
        {std::ofstream out(malformed,std::ios::binary);
         out<<"SalixRealm:\n  format_version: 1\n  document_guid: invalid\nRealm:\n  Entities: []\n";
         out.close();REQUIRE(out.good());}
        const auto outside=project.root/"Unowned.realmy";
        {std::ofstream out(outside,std::ios::binary);out<<"Entities: []\n";out.close();REQUIRE(out.good());}
        std::string error;
        const auto native=Salix::encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Valid}\nEntities: []\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(native.has_value());
        const auto valid=project.root/"Assets/Realms/Valid.realmy";
        {std::ofstream out(valid,std::ios::binary);out<<*native;out.close();REQUIRE(out.good());}
        projects.set_project_to_load("Retained.salixproj");
        projects.set_loaded_project_directory("RetainedRoot");
        const auto original_root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        for(const auto& rejected:{fs::canonical(malformed),fs::canonical(outside)}) {
            state.set_launch_target_for_testing(rejected.string());
            REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",
                [&]{state.update(0.0f);}));
            CHECK(engine.switch_state_calls==0);
            CHECK(projects.get_project_to_load()=="Retained.salixproj");
            CHECK(projects.get_loaded_project_directory()=="RetainedRoot");
            CHECK(projects.consume_editor_realm_target().empty());
            CHECK(Salix::g_project_root_path==original_root);
        }
        state.set_launch_target_for_testing(fs::canonical(valid).string());
        REQUIRE(frame.activate_button("Welcome to Salix Game Studio!","Open Project",
            [&]{state.update(0.0f);}));
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(fs::equivalent(projects.get_project_to_load(),descriptor));
        CHECK(projects.consume_editor_realm_target()==fs::canonical(valid).string());
        CHECK(projects.consume_editor_realm_target().empty());
        std::ifstream source(valid,std::ios::binary);
        std::string source_bytes(std::istreambuf_iterator<char>{source},std::istreambuf_iterator<char>{});
        CHECK(source_bytes==*native);
        state.on_exit();
    }

    // QA-006 teaching: Launcher first-frame setup owns/reuses dialog keys; callback acceptance or explicit button sets the corresponding transition flag, while cancel/reject leaves state unchanged. Headless GUI action verifies the given route, not physical picker usability.
    // Observable (CHECK): engine.switch_state_calls==0.
    TEST_CASE("Open Project picker rejects ambiguous owner and recovers after ambiguity removed") {
        namespace fs=std::filesystem;
        Batch7247ProjectRootGuard root_guard;
        Batch7247ImGuiFrame frame;MockEngineInterface engine;Batch7247LaunchGui gui;
        Salix::ProjectManager projects;Cri077p2OpenProject project;
        const auto descriptor=project.descriptor("Owner.salixproj");
        const auto other=project.descriptor("Second.salixproj");
        REQUIRE(fs::create_directories(project.root/"Assets/Realms"));
        std::string error;
        const auto native=Salix::encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Selected}\nEntities: []\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(native.has_value());
        const auto file=project.root/"Assets/Realms/Selected.rlmy";
        {std::ofstream out(file,std::ios::binary);out<<*native;out.close();REQUIRE(out.good());}
        const auto target=fs::canonical(file);
        const auto original_root=Salix::g_project_root_path;
        Salix::LaunchState state;state.on_enter(batch7247_launch_context(engine,&gui,&projects));
        frame.run([&]{state.update(0.0f);});
        Salix::FileDialogResult selected{};
        selected.is_ok=true;selected.file_path_name=target.string();selected.folder_path="IgnoredFolder";
        gui.queue_result("ChooseExistingProject",selected);
        frame.run([&]{state.update(0.0f);});
        CHECK(engine.switch_state_calls==0);
        CHECK(projects.get_project_to_load().empty());
        CHECK(projects.consume_editor_realm_target().empty());
        CHECK(Salix::g_project_root_path==original_root);
        REQUIRE(fs::remove(other));
        gui.queue_result("ChooseExistingProject",selected);
        frame.run([&]{state.update(0.0f);});
        CHECK(engine.switch_state_calls==1);
        CHECK(engine.current_state==Salix::AppStateType::Editor);
        CHECK(fs::equivalent(projects.get_project_to_load(),descriptor));
        CHECK(projects.consume_editor_realm_target()==target.string());
        CHECK(projects.consume_editor_realm_target().empty());
        std::ifstream source(file,std::ios::binary);
        std::string source_bytes(std::istreambuf_iterator<char>{source},std::istreambuf_iterator<char>{});
        CHECK(source_bytes==*native);
        state.on_exit();
    }
}
