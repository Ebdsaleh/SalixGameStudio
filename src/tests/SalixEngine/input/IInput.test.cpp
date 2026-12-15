// QA-006 educational scope: MockIInput captures single InputType requests, vectors and integer held durations without polling physical devices.
// It returns separately injected answers for down, held, just-released, released and up states: no real frame-transition inference occurs here.
#include <doctest.h>
#include <Salix/input/IInput.h>
#include <Tests/SalixEngine/mocking/input/MockIInput.h>
#include <memory>
#include <vector>

TEST_SUITE("Salix::input::IInputBatch1347") {
    // QA-006 teaching: A single down query through IInput forwards the requested InputType to the fake; the injected answer controls the outcome.
    TEST_CASE("input interface single down query dispatches requested input type") {
        MockIInput input;
        input.down_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->is_down(Salix::InputType::Keycode));
        CHECK(input.last_single_input == Salix::InputType::Keycode);
    }

    // QA-006 teaching: Held is a separate query channel, not inferred from the down result.
    TEST_CASE("input interface held query is independent from down query") {
        MockIInput input;
        input.down_result = false;
        input.held_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK_FALSE(interface_ptr->is_down(Salix::InputType::Button));
        CHECK(interface_ptr->is_held_down(Salix::InputType::Button));
        CHECK(input.last_single_input == Salix::InputType::Button);
    }

    // QA-006 teaching: Duration is an integer at this interface boundary and must be forwarded exactly with input type.
    TEST_CASE("input interface held duration forwards exact duration") {
        MockIInput input;
        input.held_for_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->is_held_down_for(Salix::InputType::Axis, 3));
        CHECK(input.last_single_input == Salix::InputType::Axis);
        CHECK(input.last_duration == 3);
    }

    // QA-006 teaching: Just-released and released are separate configured methods, not synonyms in the mock contract.
    TEST_CASE("input interface distinguishes just released from released") {
        MockIInput input;
        input.just_released_result = true;
        input.released_result = false;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->was_just_released(Salix::InputType::Point));
        CHECK_FALSE(interface_ptr->was_released(Salix::InputType::Point));
    }

    // QA-006 teaching: Up-state query has its own answer channel, making negative and contradictory mock configurations testable.
    TEST_CASE("input interface up state can be configured independently") {
        MockIInput input;
        input.up_result = false;
        Salix::IInput* interface_ptr = &input;
        CHECK_FALSE(interface_ptr->is_up(Salix::InputType::Keycode));
        input.up_result = true;
        CHECK(interface_ptr->is_up(Salix::InputType::Keycode));
    }

    // QA-006 teaching: Multiple-down passes a complete ordered vector of InputType values rather than collapsing to one key.
    TEST_CASE("input interface multiple down forwards complete input vector") {
        MockIInput input;
        input.multiple_down_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->multiple_are_down({Salix::InputType::Keycode, Salix::InputType::Button}));
        REQUIRE(input.last_multiple_inputs.size() == 2);
        CHECK(input.last_multiple_inputs[0] == Salix::InputType::Keycode);
        CHECK(input.last_multiple_inputs[1] == Salix::InputType::Button);
    }

    // QA-006 teaching: Multiple-held-for forwards both input vector and duration so clients cannot accidentally drop the threshold.
    TEST_CASE("input interface multiple held duration forwards vector and duration") {
        MockIInput input;
        input.multiple_held_for_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->multiple_are_held_down_for(
            {Salix::InputType::Button, Salix::InputType::Axis}, 5));
        CHECK(input.last_duration == 5);
        REQUIRE(input.last_multiple_inputs.size() == 2);
    }

    // QA-006 teaching: Multiple release queries must use their corresponding configured outputs and not one shared result.
    TEST_CASE("input interface multiple release contracts remain independently configurable") {
        MockIInput input;
        input.multiple_just_released_result = true;
        input.multiple_released_result = false;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->multiple_were_just_released({Salix::InputType::Keycode}));
        CHECK_FALSE(interface_ptr->multiple_were_released({Salix::InputType::Keycode}));
    }

    // QA-006 teaching: Multiple-up forwards the full vector in original ordering; this fake does no set normalization.
    TEST_CASE("input interface multiple up query preserves supplied ordering") {
        MockIInput input;
        input.multiple_up_result = true;
        Salix::IInput* interface_ptr = &input;
        CHECK(interface_ptr->multiple_are_up({
            Salix::InputType::Point, Salix::InputType::Axis, Salix::InputType::Button}));
        REQUIRE(input.last_multiple_inputs.size() == 3);
        CHECK(input.last_multiple_inputs[0] == Salix::InputType::Point);
        CHECK(input.last_multiple_inputs[2] == Salix::InputType::Button);
    }

    // QA-006 teaching: IInput has a virtual destructor so owning a fake through the base safely cleans up.
    TEST_CASE("input interface supports polymorphic destruction") {
        std::unique_ptr<Salix::IInput> input = std::make_unique<MockIInput>();
        REQUIRE(input != nullptr);
        CHECK(input->is_up(Salix::InputType::Keycode));
    }
}

TEST_SUITE("Salix::input::IInputBatch6647") {
    // QA-006 teaching: Each single input query records its requested enum, letting callers verify which input domain they asked about.
    TEST_CASE("batch6647 each single input query records requested type") {
        MockIInput input;
        input.is_down(Salix::InputType::Button);
        CHECK(input.last_single_input == Salix::InputType::Button);
        input.is_held_down(Salix::InputType::Axis);
        CHECK(input.last_single_input == Salix::InputType::Axis);
        input.is_up(Salix::InputType::Point);
        CHECK(input.last_single_input == Salix::InputType::Point);
    }

    // QA-006 teaching: A negative held duration is transported literally for boundary testing, not treated as real elapsed time.
    TEST_CASE("batch6647 negative held duration is transported exactly") {
        MockIInput input;
        input.held_for_result = true;
        CHECK(input.is_held_down_for(Salix::InputType::Keycode, -6647));
        CHECK(input.last_duration == -6647);
    }

    // QA-006 teaching: A zero held duration likewise must reach the fake unchanged instead of being replaced by a default.
    TEST_CASE("batch6647 zero held duration is transported exactly") {
        MockIInput input;
        input.held_for_result = true;
        CHECK(input.is_held_down_for(Salix::InputType::Button, 0));
        CHECK(input.last_duration == 0);
    }

    // QA-006 teaching: An empty multiple-down vector stays empty and is passed to the fake even when its return result is injected.
    TEST_CASE("batch6647 empty multiple down vector is forwarded unchanged") {
        MockIInput input;
        input.multiple_down_result = true;
        CHECK(input.multiple_are_down({}));
        CHECK(input.last_multiple_inputs.empty());
    }

    // QA-006 teaching: Repeated entries and vector ordering must be preserved across multiple-held queries.
    TEST_CASE("batch6647 multiple held vector preserves duplicate entries and order") {
        MockIInput input;
        input.multiple_held_result = true;
        CHECK(input.multiple_are_held_down({
            Salix::InputType::Axis, Salix::InputType::Axis, Salix::InputType::Button}));
        REQUIRE(input.last_multiple_inputs.size() == 3);
        CHECK(input.last_multiple_inputs[0] == Salix::InputType::Axis);
        CHECK(input.last_multiple_inputs[1] == Salix::InputType::Axis);
        CHECK(input.last_multiple_inputs[2] == Salix::InputType::Button);
    }

    // QA-006 teaching: The integer duration and ordered vector must both be recorded, including negative threshold requests.
    TEST_CASE("batch6647 multiple held duration records vector and negative duration") {
        MockIInput input;
        input.multiple_held_for_result = true;
        CHECK(input.multiple_are_held_down_for(
            {Salix::InputType::Keycode, Salix::InputType::Point}, -47));
        CHECK(input.last_duration == -47);
        REQUIRE(input.last_multiple_inputs.size() == 2);
    }

    // QA-006 teaching: Multiple just-released and multiple released are independent result channels even for identical inputs.
    TEST_CASE("batch6647 multiple just released result is independent from released result") {
        MockIInput input;
        input.multiple_just_released_result = false;
        input.multiple_released_result = true;
        CHECK_FALSE(input.multiple_were_just_released({Salix::InputType::Button}));
        CHECK(input.multiple_were_released({Salix::InputType::Button}));
    }

    // QA-006 teaching: Multiple-up is independently configurable from multiple-down and multiple-held.
    TEST_CASE("batch6647 multiple up result can be controlled independently") {
        MockIInput input;
        input.multiple_up_result = false;
        CHECK_FALSE(input.multiple_are_up({Salix::InputType::Keycode}));
        input.multiple_up_result = true;
        CHECK(input.multiple_are_up({Salix::InputType::Keycode}));
    }

    // QA-006 teaching: Contradictory true state answers demonstrate this is a controllable interface fake, not a real physical state machine.
    TEST_CASE("batch6647 single query results may all be configured true simultaneously") {
        MockIInput input;
        input.down_result = true;
        input.held_result = true;
        input.just_released_result = true;
        input.released_result = true;
        input.up_result = true;
        CHECK(input.is_down(Salix::InputType::Keycode));
        CHECK(input.is_held_down(Salix::InputType::Keycode));
        CHECK(input.was_just_released(Salix::InputType::Keycode));
        CHECK(input.was_released(Salix::InputType::Keycode));
        CHECK(input.is_up(Salix::InputType::Keycode));
    }

    // QA-006 teaching: Polymorphic IInput calls observe changes in injected fake results without replacing the instance.
    TEST_CASE("batch6647 polymorphic input reflects later mock result changes") {
        auto concrete = std::make_unique<MockIInput>();
        std::unique_ptr<Salix::IInput> input = std::move(concrete);
        CHECK_FALSE(input->is_down(Salix::InputType::Keycode));
        auto* mock = dynamic_cast<MockIInput*>(input.get());
        REQUIRE(mock != nullptr);
        mock->down_result = true;
        CHECK(input->is_down(Salix::InputType::Keycode));
    }
}
