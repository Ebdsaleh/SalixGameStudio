// Tests for Editor/EditorContext.
#include "fixtures/RealmFixtures.h"

namespace {
using namespace EditorCri;

}
// Test contract: EditorContext manages borrowed GUI/renderer services, authored selection and deferred per-frame work. These cases teach which operations are immediate, which are queued, and why a detached command must not outlive its originating document activation.
TEST_SUITE("EditorCRI003_EditorContext") {
    // Why: An uninitialised EditorContext borrows no renderer, GUI or event dispatcher; clients must bind these dependencies before dereference.
    TEST_CASE("CRI003 EditorContext: context starts without borrowed services") {
        EditorContext c;CHECK(c.init_context==nullptr);CHECK(c.renderer==nullptr);CHECK(c.event_manager==nullptr);CHECK(c.preview_realm==nullptr);
    }

    // Why: Start with YAML authoring mode and invalid selection IDs: no entity or component can be implicitly active at context creation.
    TEST_CASE("CRI003 EditorContext: context starts in YAML mode with no selection") {
        EditorContext c;CHECK(c.data_mode==EditorDataMode::Yaml);CHECK_FALSE(c.selected_entity_id.is_valid());CHECK_FALSE(c.selected_element_id.is_valid());CHECK(c.selected_entity==nullptr);
    }

    // Why: add_deferred_command stores a callable without executing it; the frame executor owns the later execution boundary.
    TEST_CASE("CRI003 EditorContext: deferred command is stored without immediate execution") {
        EditorContext c;int n=0;c.add_deferred_command([&]{++n;});CHECK(n==0);CHECK_FALSE(c.is_deferred_commands_empty());REQUIRE(c.deferred_commands.size()==1);c.deferred_commands[0]();CHECK(n==1);
    }

    // Why: The queue preserves submission order, so destructive edits and dependent UI actions can run deterministically in sequence.
    TEST_CASE("CRI003 EditorContext: queued commands retain insertion order") {
        EditorContext c;std::vector<int> seen;c.add_deferred_command([&]{seen.push_back(1);});c.add_deferred_command([&]{seen.push_back(2);});for(auto& cmd:c.deferred_commands)cmd();REQUIRE(seen.size()==2);CHECK(seen[0]==1);CHECK(seen[1]==2);
    }

    // Why: clear_deferred_commands discards queued work without side effects; cancellation must not execute stale edits.
    TEST_CASE("CRI003 EditorContext: clearing deferred commands does not execute them") {
        EditorContext c;int n=0;c.add_deferred_command([&]{++n;});c.clear_deferred_commands();CHECK(n==0);CHECK(c.is_deferred_commands_empty());
    }

    // Why: The synchronization queue is distinct from deferred commands: clearing one must not silently lose the other.
    TEST_CASE("CRI003 EditorContext: clearing deferred queue leaves synchronization queue intact") {
        EditorContext c;c.sync_queue.push_back([]{});c.add_deferred_command([]{});c.clear_deferred_commands();CHECK(c.is_deferred_commands_empty());CHECK(c.sync_queue.size()==1);
    }

    // Why: Different EditorContext instances keep their own work queues; changing projects must not leak commands between editors.
    TEST_CASE("CRI003 EditorContext: independent contexts do not share command queues") {
        EditorContext a,b;a.add_deferred_command([]{});CHECK_FALSE(a.is_deferred_commands_empty());CHECK(b.is_deferred_commands_empty());
    }

    // Why: A lambda's value capture snapshots its argument when queued; later mutation of the source variable does not rewrite the action.
    TEST_CASE("CRI003 EditorContext: commands retain value captures after original changes") {
        EditorContext c;int original=3,seen=0;c.add_deferred_command([original,&seen]{seen=original;});original=9;c.deferred_commands[0]();CHECK(seen==3);
    }

    // Why: Discarding a deferred command releases its owned captures; stale callbacks must not keep editor resources alive.
    TEST_CASE("CRI003 EditorContext: clearing queue releases owned captures") {
        EditorContext c;auto p=std::make_shared<int>(7);std::weak_ptr<int> weak=p;c.add_deferred_command([p]{});p.reset();CHECK_FALSE(weak.expired());c.clear_deferred_commands();CHECK(weak.expired());
    }

    // Why: After a cancellation, a fresh command can be scheduled and run in the next frame without replaying the old work.
    TEST_CASE("CRI003 EditorContext: cleared queue can accept subsequent frame commands") {
        EditorContext c;int n=0;c.add_deferred_command([&]{n=1;});c.clear_deferred_commands();c.add_deferred_command([&]{n=2;});REQUIRE(c.deferred_commands.size()==1);c.deferred_commands[0]();CHECK(n==2);
    }
}

TEST_SUITE("CRI077h3b1_RealmScope") {
    using namespace EditorCri;
    // Why: Detaching a deferred batch prevents it from executing in a different activation, including after returning to the original authored document.
    TEST_CASE("Detached deferred batch cannot execute in another activation including return to original document") {
        EditorContext c;
        int first=0, second=0;
        auto old=c.realm_edit_token();
        c.add_deferred_command([&]{++first;});
        auto detached=std::move(c.deferred_commands);
        c.deferred_commands.clear();
        REQUIRE(detached.size()==1);
        c.begin_realm_edit_scope();
        CHECK(old.expired());
        c.begin_realm_edit_scope();
        detached[0]();
        CHECK(first==0);
        c.add_deferred_command([&]{++second;});
        REQUIRE(c.deferred_commands.size()==1);
        c.deferred_commands[0]();
        CHECK(second==1);
        c.end_realm_edit_scope();
        c.deferred_commands[0]();
        CHECK(second==1);
        c.add_deferred_command([&]{++first;});
        CHECK(c.deferred_commands.size()==1);
    }

    // Why: Selection reset must not reset editor manager ownership or unrelated queued tasks; invalid pointers and work queues are independent state.
    TEST_CASE("Selection reset preserves authoring ownership and queued work") {
        EditorContext c;
        c.editor_realm_manager=std::make_unique<EditorRealmManager>(&c);
        auto* manager=c.editor_realm_manager.get();
        c.selected_entity_id=id(11);c.selected_element_id=id(21);
        c.is_editing_property=true;
        c.add_deferred_command([]{});
        c.sync_queue.push_back([]{});
        c.clear_realm_selection();
        CHECK_FALSE(c.selected_entity_id.is_valid());
        CHECK_FALSE(c.selected_element_id.is_valid());
        CHECK_FALSE(c.is_editing_property);
        CHECK(c.selected_entity==nullptr);CHECK(c.selected_element==nullptr);CHECK(c.main_camera==nullptr);
        CHECK(c.editor_realm_manager.get()==manager);
        CHECK(c.deferred_commands.size()==1);CHECK(c.sync_queue.size()==1);
        CHECK_FALSE(c.realm_edit_token().expired());
    }
}
