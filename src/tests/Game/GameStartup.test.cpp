// CRI060: characterize the public Game.dll boundary without opening a project.
#include <doctest.h>
#include <Game/GameAPI.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineInterface.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
    using namespace Salix;

    // A valid EngineInterface object, not an initialized application or renderer.
    class StartupEngineStub final : public EngineInterface {
    public:
        void switch_state(AppStateType) override { ++transition_calls; }
        void set_mode(EngineMode value) override { mode = value; }
        EngineMode get_mode() const override { return mode; }
        bool is_running() const override { return running; }
        const bool is_running(bool value) override { running = value; return running; }
        float get_time_scale() const override { return time_scale; }
        void set_time_scale(float value) override { time_scale = value; }

        int transition_calls = 0;
        EngineMode mode = EngineMode::Game;
        bool running = false;
        float time_scale = 1.0f;
    };

    class ErrorCapture final {
    public:
        ErrorCapture() : previous(std::cerr.rdbuf(buffer.rdbuf())) {}
        ~ErrorCapture() { std::cerr.rdbuf(previous); }
        ErrorCapture(const ErrorCapture&) = delete;
        ErrorCapture& operator=(const ErrorCapture&) = delete;
        std::string str() const { return buffer.str(); }
    private:
        std::ostringstream buffer;
        std::streambuf* previous;
    };
}

TEST_SUITE("CRI060") {
    TEST_CASE("Game DLL factory returns separately owned game states") {
        std::unique_ptr<Salix::IAppState> first(create_game_state(Salix::AppStateType::Game));
        std::unique_ptr<Salix::IAppState> second(create_game_state(Salix::AppStateType::Game));
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
        first.reset();
        CHECK_NOTHROW(second->update(0.016f));
        CHECK_NOTHROW(second->render(nullptr));
        CHECK_NOTHROW(second->on_exit());
    }

    TEST_CASE("Game DLL factory rejects non-game and unknown state types") {
        const Salix::AppStateType unsupported[] = {
            Salix::AppStateType::None, Salix::AppStateType::Launch,
            Salix::AppStateType::Editor, Salix::AppStateType::Options,
            static_cast<Salix::AppStateType>(-1)
        };
        for (const auto type : unsupported) {
            std::unique_ptr<Salix::IAppState> state(create_game_state(type));
            CHECK(state == nullptr);
        }
    }

    TEST_CASE("Inactive game state tolerates update render and repeated exit") {
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        const auto root_before = Salix::g_project_root_path;
        CHECK_NOTHROW(state->update(0.0f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK(Salix::g_project_root_path == root_before);
    }

    TEST_CASE("Missing engine rejects startup before changing project root") {
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        Salix::InitContext context{};
        const auto root_before = Salix::g_project_root_path;
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Engine is null") != std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
    }

    TEST_CASE("Missing asset manager rejects startup before changing project root") {
        StartupEngineStub engine;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        Salix::InitContext context{};
        context.engine = &engine;
        context.engine_mode = Salix::EngineMode::Game;
        const auto root_before = Salix::g_project_root_path;
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("AssetManager is null") != std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK(engine.transition_calls == 0);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
    }
}
