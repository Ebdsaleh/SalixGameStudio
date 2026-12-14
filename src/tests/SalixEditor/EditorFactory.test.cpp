// QA-006 teaching: The factory cases verify the Editor DLL's concrete EditorState creation and safe rejection of non-Editor modes.
// QA-006 ownership review: The final two cases exercise cross-DLL TypeDrawer using an established headless ImGui fixture; their fixture-home exception is a D1-D5 proposal, not an approved migration.
// QA-006 fixture: create() immediately wraps the exported raw IAppState pointer in unique_ptr; GuiFrame owns the ImGui context used only for offscreen drawing.
// Tests for Editor/EditorFactory.
#include "fixtures/HeadlessGuiFixtures.h"
#include <Editor/states/EditorState.h>
#include <Editor/reflection/ui/TypeDrawer.h>
#include <Salix/states/IAppState.h>
namespace {
using namespace EditorCri;
std::unique_ptr<IAppState> create(AppStateType t){return std::unique_ptr<IAppState>(create_editor_state(t));}
}
TEST_SUITE("EditorCRI002_EditorFactory") {
    // QA-006 teaching: Selecting Editor must allocate an actual EditorState through the exported factory, not merely a generic non-null state.
    TEST_CASE("CRI002 EditorFactory: editor request creates actual EditorState") {
        auto p=create(AppStateType::Editor);REQUIRE(p);CHECK(dynamic_cast<EditorState*>(p.get())!=nullptr);
    }

    // QA-006 teaching: The Editor factory does not own the None mode and must return null without allocating a state.
    TEST_CASE("CRI002 EditorFactory: none request returns null") {
        CHECK(create(AppStateType::None)==nullptr);
    }

    // QA-006 teaching: Launcher construction belongs to a different factory; an Editor DLL request for Launch must be rejected.
    TEST_CASE("CRI002 EditorFactory: launch request returns null") {
        CHECK(create(AppStateType::Launch)==nullptr);
    }

    // QA-006 teaching: Game mode is not an EditorState responsibility; return null instead of manufacturing a runtime state.
    TEST_CASE("CRI002 EditorFactory: game request returns null") {
        CHECK(create(AppStateType::Game)==nullptr);
    }

    // QA-006 teaching: Options mode likewise must not instantiate the Editor implementation.
    TEST_CASE("CRI002 EditorFactory: options request returns null") {
        CHECK(create(AppStateType::Options)==nullptr);
    }

    // QA-006 teaching: An unknown enum value must fail closed rather than return a partially constructed EditorState.
    TEST_CASE("CRI002 EditorFactory: unknown enum request returns null") {
        CHECK(create(static_cast<AppStateType>(999))==nullptr);
    }

    // QA-006 teaching: Two valid factory requests must return independent owned allocations; destroying one cannot invalidate the other.
    TEST_CASE("CRI002 EditorFactory: two live factory states are independent allocations") {
        auto a=create(AppStateType::Editor);auto b=create(AppStateType::Editor);REQUIRE(a);REQUIRE(b);CHECK(a.get()!=b.get());a.reset();CHECK(dynamic_cast<EditorState*>(b.get())!=nullptr);
    }

    // QA-006 teaching: A state created through the virtual IAppState owner can be torn down before on_enter; incomplete startup must not make cleanup unsafe.
    TEST_CASE("CRI002 EditorFactory: factory state supports virtual teardown before entry") {
        auto p=create(AppStateType::Editor);REQUIRE(p);p->on_exit();p->render(nullptr);CHECK(dynamic_cast<EditorState*>(p.get())!=nullptr);
    }

    // QA-006 teaching: Use the actual Editor DLL TypeDrawer from an offscreen ImGui frame to verify its reflected integer YAML draw path without creating an OS window.
    TEST_CASE("CRI002 EditorFactory: bound offscreen context is used by actual DLL drawing") {
        GuiFrame g;Property p{};p.name="Value";p.type=PropertyType::Int;auto n=YAML::Load("{Value: 4}");CHECK(g.draw([&]{TypeDrawer::draw_yaml_property(p,n);})>0);CHECK(n["Value"].as<int>()==4);
    }

    // QA-006 teaching: Detaching/rebinding the shared ImGui context must allow the TypeDrawer to run again without mutating its bool YAML value.
    TEST_CASE("CRI002 EditorFactory: DLL context can detach then rebind without changing data") {
        GuiFrame g;set_imgui_context(nullptr);set_imgui_context(g.current);Property p{};p.name="Value";p.type=PropertyType::Bool;auto n=YAML::Load("{Value: true}");CHECK(g.draw([&]{TypeDrawer::draw_yaml_property(p,n);})>0);CHECK(n["Value"].as<bool>());
    }
}
