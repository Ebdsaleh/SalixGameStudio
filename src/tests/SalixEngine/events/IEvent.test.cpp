// QA-006: IEvent declares category bitmask helpers, neutral native/block defaults, and polymorphic cloning.
// QA-006 cross-owner review: Historical BeforeElementPurgedEvent and BeforeEntityPurgedEvent header contracts also reside here.
// QA-006: Those are event-header payload tests (GUID pair vs borrowed Entity pointer), not evidence of Realm deletion; D1-D5 ownership remains unapproved.
// QA-006 lifetime: A BeforeEntityPurgedEvent holds a non-owning Entity*; a clone does not extend the Entity lifetime.
#include <doctest.h>
#include <Salix/events/IEvent.h>
#include <Salix/events/BeforeElementPurgedEvent.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/ecs/Entity.h>
#include <Salix/core/SimpleGuid.h>
#include <memory>
#include <string>
#include <utility>

namespace {
class Batch1347Event : public Salix::IEvent {
public:
    Batch1347Event(
        Salix::EventType type = Salix::EventType::AppTick,
        std::string name = "Batch1347Event",
        int categories = static_cast<int>(Salix::EventCategory::Application))
        : type_(type), name_(std::move(name)), categories_(categories) {}

    Salix::EventType get_event_type() const override { return type_; }
    const char* get_name() const override { return name_.c_str(); }
    int get_category_flags() const override { return categories_; }
    void* get_native_handle() override { return native_handle_; }
    bool should_block() const override { return block_; }
    void set_block(bool block) override { block_ = block; }
    std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<Batch1347Event>(*this); }

    void set_native_handle(void* handle) { native_handle_ = handle; }

private:
    Salix::EventType type_;
    std::string name_;
    int categories_;
    void* native_handle_ = nullptr;
    bool block_ = false;
};

class Batch1347DefaultEvent : public Salix::IEvent {
public:
    Salix::EventType get_event_type() const override { return Salix::EventType::AppUpdate; }
    const char* get_name() const override { return "DefaultEvent"; }
    int get_category_flags() const override { return static_cast<int>(Salix::EventCategory::Application); }
    std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<Batch1347DefaultEvent>(*this); }
};
}

TEST_SUITE("Salix::events::IEventBatch1347") {
    // QA-006 contract: The default to_string implementation uses virtual get_name, so concrete subclasses supply meaningful diagnostics without overriding it.
    TEST_CASE("event default to_string delegates to event name") {
        Batch1347DefaultEvent event;
        CHECK(event.to_string() == "DefaultEvent");
    }

    // QA-006 contract: Bitwise category operators return an integer mask while keeping the enum values scoped and type-safe.
    TEST_CASE("event category bitwise helpers combine strongly typed flags") {
        const int flags = Salix::EventCategory::Input | Salix::EventCategory::Keyboard | Salix::EventCategory::Editor;
        CHECK((flags & static_cast<int>(Salix::EventCategory::Input)) != 0);
        CHECK((flags & static_cast<int>(Salix::EventCategory::Keyboard)) != 0);
        CHECK((flags & static_cast<int>(Salix::EventCategory::Editor)) != 0);
    }

    // QA-006 contract: Application membership queries only the application bit and must not infer unrelated categories.
    TEST_CASE("event application category helper reports configured membership") {
        Batch1347Event event;
        CHECK(event.is_application_event());
        CHECK_FALSE(event.is_input_event());
    }

    // QA-006 contract: Keyboard events can also be general Input; membership tests allow several distinct flags to coexist.
    TEST_CASE("event input and keyboard helpers can both be true") {
        const int categories = Salix::EventCategory::Input | Salix::EventCategory::Keyboard;
        Batch1347Event event(Salix::EventType::KeyPressed, "KeyPressed", categories);
        CHECK(event.is_input_event());
        CHECK(event.is_keyboard_event());
        CHECK_FALSE(event.is_mouse_event());
    }

    // QA-006 contract: Mouse and MouseButton classification are separate bits; a pointer-axis event need not be a button press.
    TEST_CASE("event mouse and mouse button helpers distinguish pointer categories") {
        const int categories = Salix::EventCategory::Input | Salix::EventCategory::Mouse | Salix::EventCategory::MouseButton;
        Batch1347Event event(Salix::EventType::MouseButtonPressed, "MouseButtonPressed", categories);
        CHECK(event.is_input_event());
        CHECK(event.is_mouse_event());
        CHECK(event.is_mouse_button_event());
        CHECK_FALSE(event.is_keyboard_event());
    }

    // QA-006 contract: None is a zero mask and must never satisfy a concrete category predicate.
    TEST_CASE("event none category is not reported as any concrete category") {
        Batch1347Event event(Salix::EventType::None, "None", static_cast<int>(Salix::EventCategory::None));
        CHECK_FALSE(event.is_application_event());
        CHECK_FALSE(event.is_input_event());
        CHECK_FALSE(event.is_keyboard_event());
        CHECK_FALSE(event.is_mouse_event());
    }

    // QA-006 contract: Default native handle is null and default blocking is false for events with no platform-specific transport.
    TEST_CASE("event interface default native handle and blocking behavior are neutral") {
        Batch1347DefaultEvent event;
        CHECK(event.get_native_handle() == nullptr);
        CHECK_FALSE(event.should_block());
        event.set_block(true);
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: A derived event may override native pointer and blocking controls without changing IEvent's neutral defaults.
    TEST_CASE("event implementation can expose native handle and mutable blocking state") {
        Batch1347Event event;
        int native = 42;
        event.set_native_handle(&native);
        event.set_block(true);
        CHECK(event.get_native_handle() == &native);
        CHECK(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: Handled is independent caller-visible dispatch bookkeeping, not a category or blocking flag.
    TEST_CASE("event handled flag is independent of category and block state") {
        Batch1347Event event;
        CHECK_FALSE(event.handled);
        event.handled = true;
        CHECK(event.handled);
        CHECK(event.is_application_event());
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: Cloning polymorphically must keep the concrete event type and copied handled flag.
    TEST_CASE("event clone preserves dynamic contract and handled state") {
        Batch1347Event event(Salix::EventType::WindowClose, "CloseProbe",
            static_cast<int>(Salix::EventCategory::Application));
        event.handled = true;
        event.set_block(true);
        auto clone = event.clone();
        REQUIRE(clone != nullptr);
        CHECK(clone->get_event_type() == Salix::EventType::WindowClose);
        CHECK(std::string(clone->get_name()) == "CloseProbe");
        CHECK(clone->handled);
        CHECK(clone->should_block());
    }
}

namespace {
class Batch1847Event : public Salix::IEvent {
public:
    Batch1847Event(int flags, std::string name = "Batch1847Event") : flags_(flags), name_(std::move(name)) {}
    Salix::EventType get_event_type() const override { return Salix::EventType::AppUpdate; }
    const char* get_name() const override { return name_.c_str(); }
    int get_category_flags() const override { return flags_; }
    std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<Batch1847Event>(*this); }
private:
    int flags_;
    std::string name_;
};
}

TEST_SUITE("Salix::events::IEventBatch1847") {
    // QA-006 contract: Combining enum-class categories produces the expected integer mask with no accidental bit overlap.
    TEST_CASE("two strongly typed categories combine into the expected integer mask") {
        const int flags = Salix::EventCategory::Application | Salix::EventCategory::Input;
        CHECK(flags == (static_cast<int>(Salix::EventCategory::Application) | static_cast<int>(Salix::EventCategory::Input)));
    }

    // QA-006 contract: An integer mask can be combined with another enum-class category in a chained expression.
    TEST_CASE("integer-left category operator supports chaining a third category") {
        const int first = Salix::EventCategory::Input | Salix::EventCategory::Keyboard;
        const int flags = first | Salix::EventCategory::Editor;
        CHECK((flags & static_cast<int>(Salix::EventCategory::Editor)) != 0);
        CHECK((flags & static_cast<int>(Salix::EventCategory::Keyboard)) != 0);
    }

    // QA-006 contract: MouseAxis must be discoverable through generic is_in_category even without a dedicated helper.
    TEST_CASE("mouse-axis membership is queryable through generic category helper") {
        Batch1847Event event(static_cast<int>(Salix::EventCategory::MouseAxis));
        CHECK(event.is_in_category(Salix::EventCategory::MouseAxis));
        CHECK_FALSE(event.is_mouse_event());
    }

    // QA-006 contract: Editor and Input can coexist without automatically becoming Keyboard events.
    TEST_CASE("editor and input categories can coexist without implying keyboard input") {
        const int flags = Salix::EventCategory::Input | Salix::EventCategory::Editor;
        Batch1847Event event(flags);
        CHECK(event.is_input_event());
        CHECK(event.is_in_category(Salix::EventCategory::Editor));
        CHECK_FALSE(event.is_keyboard_event());
    }

    // QA-006 contract: A Mouse-only flag does not imply MouseButton membership; consumers must check the required bit.
    TEST_CASE("mouse category alone does not imply mouse-button category") {
        Batch1847Event event(static_cast<int>(Salix::EventCategory::Mouse));
        CHECK(event.is_mouse_event());
        CHECK_FALSE(event.is_mouse_button_event());
    }

    // QA-006 contract: All explicitly set bits must be queryable regardless of the other flags in the mask.
    TEST_CASE("combined concrete categories report each requested membership") {
        const int flags = Salix::EventCategory::Application | Salix::EventCategory::Input |
            Salix::EventCategory::Keyboard | Salix::EventCategory::Mouse | Salix::EventCategory::MouseButton;
        Batch1847Event event(flags);
        CHECK(event.is_application_event()); CHECK(event.is_input_event()); CHECK(event.is_keyboard_event());
        CHECK(event.is_mouse_event()); CHECK(event.is_mouse_button_event());
    }

    // QA-006 contract: The base set_block method is deliberately inert; do not infer dispatch suppression without an override.
    TEST_CASE("base blocking setter remains an intentional no-op") {
        Batch1847Event event(static_cast<int>(Salix::EventCategory::Application));
        CHECK_FALSE(event.should_block());
        event.set_block(true);
        CHECK_FALSE(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: Mutating other event fields must not create a native pointer when get_native_handle uses the base default.
    TEST_CASE("base native handle remains null across unrelated state mutations") {
        Batch1847Event event(static_cast<int>(Salix::EventCategory::Application));
        event.handled = true;
        event.set_block(true);
        CHECK(event.get_native_handle() == nullptr);
    }

    // QA-006 contract: Cloning retains the concrete name, categories and current handled state before either copy is modified.
    TEST_CASE("clone preserves name category membership and handled flag") {
        Batch1847Event event(Salix::EventCategory::Input | Salix::EventCategory::Editor, "CloneProbe");
        event.handled = true;
        auto clone = event.clone();
        REQUIRE(clone != nullptr);
        CHECK(std::string(clone->get_name()) == "CloneProbe");
        CHECK(clone->is_input_event());
        CHECK(clone->is_in_category(Salix::EventCategory::Editor));
        CHECK(clone->handled);
    }

    // QA-006 contract: An event clone copies handled by value so later changes do not change the original event.
    TEST_CASE("cloned handled state is independent from the source after cloning") {
        Batch1847Event event(static_cast<int>(Salix::EventCategory::Application));
        auto clone = event.clone();
        REQUIRE(clone != nullptr);
        clone->handled = true;
        CHECK_FALSE(event.handled);
        CHECK(clone->handled);
    }
}

TEST_SUITE("Salix::events::BeforeElementPurgedEventBatch1147") {
    // QA-006 contract: BeforeElementPurgedEvent stores both element and parent GUIDs exactly as supplied, without database lookup.
    TEST_CASE("event preserves element and parent identifiers exactly") {
        const auto element = Salix::SimpleGuid::from_value(101);
        const auto parent = Salix::SimpleGuid::from_value(202);
        Salix::BeforeElementPurgedEvent event(element, parent);
        CHECK(event.element_id == element);
        CHECK(event.parent_id == parent);
    }

    // QA-006 contract: An invalid element ID does not automatically invalidate an independently supplied parent GUID.
    TEST_CASE("event accepts invalid element identifier without altering valid parent identity") {
        const auto parent = Salix::SimpleGuid::from_value(22);
        Salix::BeforeElementPurgedEvent event(Salix::SimpleGuid::invalid(), parent);
        CHECK_FALSE(event.element_id.is_valid());
        CHECK(event.parent_id == parent);
    }

    // QA-006 contract: An invalid parent ID does not rewrite a valid element GUID in the payload.
    TEST_CASE("event accepts invalid parent identifier without altering valid element identity") {
        const auto element = Salix::SimpleGuid::from_value(33);
        Salix::BeforeElementPurgedEvent event(element, Salix::SimpleGuid::invalid());
        CHECK(event.element_id == element);
        CHECK_FALSE(event.parent_id.is_valid());
    }

    // QA-006 contract: The concrete static and virtual type IDs must agree for BeforeElementPurged filtering.
    TEST_CASE("static and virtual event type identities agree") {
        Salix::BeforeElementPurgedEvent event({}, {});
        CHECK(Salix::BeforeElementPurgedEvent::get_static_type() == Salix::EventType::BeforeElementPurged);
        CHECK(event.get_event_type() == Salix::BeforeElementPurgedEvent::get_static_type());
    }

    // QA-006 contract: The default event string is the concrete BeforeElementPurged name, not an object address or GUID.
    TEST_CASE("event name and default string representation identify BeforeElementPurged") {
        Salix::BeforeElementPurgedEvent event({}, {});
        CHECK(std::string(event.get_name()) == "BeforeElementPurged");
        CHECK(event.to_string() == "BeforeElementPurged");
    }

    // QA-006 contract: BeforeElementPurged is Editor-only, not a keyboard or application event.
    TEST_CASE("purge notification exposes exactly the editor category") {
        Salix::BeforeElementPurgedEvent event({}, {});
        CHECK(event.get_category_flags() == static_cast<int>(Salix::EventCategory::Editor));
        CHECK(event.is_in_category(Salix::EventCategory::Editor));
        CHECK_FALSE(event.is_application_event());
        CHECK_FALSE(event.is_input_event());
    }

    // QA-006 contract: Polymorphic cloning preserves both identifier fields and the concrete purge-event class.
    TEST_CASE("clone preserves both identifiers and concrete event type") {
        const auto element = Salix::SimpleGuid::from_value(77);
        const auto parent = Salix::SimpleGuid::from_value(88);
        Salix::BeforeElementPurgedEvent source(element, parent);
        std::unique_ptr<Salix::IEvent> clone = source.clone();
        REQUIRE(clone != nullptr);
        auto* concrete = dynamic_cast<Salix::BeforeElementPurgedEvent*>(clone.get());
        REQUIRE(concrete != nullptr);
        CHECK(concrete->element_id == element);
        CHECK(concrete->parent_id == parent);
    }

    // QA-006 contract: Handled state is copied to the clone but independently mutable after cloning.
    TEST_CASE("clone copies handled state while remaining independently mutable") {
        Salix::BeforeElementPurgedEvent source({}, {});
        source.handled = true;
        auto clone = source.clone();
        REQUIRE(clone != nullptr);
        CHECK(clone->handled);
        clone->handled = false;
        CHECK(source.handled);
        CHECK_FALSE(clone->handled);
    }

    // QA-006 contract: Pure Editor purge notifications inherit null native-pointer behavior.
    TEST_CASE("editor purge event uses default null native handle") {
        Salix::BeforeElementPurgedEvent event({}, {});
        Salix::IEvent* base = &event;
        CHECK(base->get_native_handle() == nullptr);
    }

    // QA-006 contract: With no explicit override, a purge notification remains nonblocking by default.
    TEST_CASE("editor purge event retains default nonblocking contract") {
        Salix::BeforeElementPurgedEvent event({}, {});
        CHECK_FALSE(event.should_block());
        event.set_block(true);
        CHECK_FALSE(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }
}


TEST_SUITE("Salix::events::BeforeElementPurgedEventBatch2047") {
    // QA-006 contract: Retargeting one GUID field after construction must not silently change the other.
    TEST_CASE("event payload identifiers can be retargeted independently after construction") {
        Salix::BeforeElementPurgedEvent event(Salix::SimpleGuid::from_value(1), Salix::SimpleGuid::from_value(2));
        event.element_id = Salix::SimpleGuid::from_value(3);
        CHECK(event.element_id == Salix::SimpleGuid::from_value(3));
        CHECK(event.parent_id == Salix::SimpleGuid::from_value(2));
    }
    // QA-006 contract: Copy construction carries GUID payload and handled state by value.
    TEST_CASE("copy construction preserves payload and handled state") {
        Salix::BeforeElementPurgedEvent source(Salix::SimpleGuid::from_value(10), Salix::SimpleGuid::from_value(20));
        source.handled = true;
        Salix::BeforeElementPurgedEvent copy(source);
        CHECK(copy.element_id == source.element_id); CHECK(copy.parent_id == source.parent_id); CHECK(copy.handled);
    }
    // QA-006 contract: Copy assignment must replace the target's GUIDs and handled flag with the source snapshot.
    TEST_CASE("copy assignment replaces both identifiers and handled state") {
        Salix::BeforeElementPurgedEvent source(Salix::SimpleGuid::from_value(30), Salix::SimpleGuid::from_value(40));
        source.handled = true;
        Salix::BeforeElementPurgedEvent destination(Salix::SimpleGuid::from_value(1), Salix::SimpleGuid::from_value(2));
        destination = source;
        CHECK(destination.element_id == Salix::SimpleGuid::from_value(30));
        CHECK(destination.parent_id == Salix::SimpleGuid::from_value(40)); CHECK(destination.handled);
    }
    // QA-006 contract: Even two invalid IDs are stable payload values when an event is cloned.
    TEST_CASE("clone preserves two invalid payload identifiers") {
        Salix::BeforeElementPurgedEvent source(Salix::SimpleGuid::invalid(), Salix::SimpleGuid::invalid());
        auto clone = source.clone(); REQUIRE(clone != nullptr);
        auto* concrete = dynamic_cast<Salix::BeforeElementPurgedEvent*>(clone.get()); REQUIRE(concrete != nullptr);
        CHECK_FALSE(concrete->element_id.is_valid()); CHECK_FALSE(concrete->parent_id.is_valid());
    }
    // QA-006 contract: Changing cloned GUIDs cannot mutate the source event's GUID values.
    TEST_CASE("mutating cloned identifiers never changes source payload") {
        Salix::BeforeElementPurgedEvent source(Salix::SimpleGuid::from_value(50), Salix::SimpleGuid::from_value(60));
        auto clone = source.clone(); auto* concrete = dynamic_cast<Salix::BeforeElementPurgedEvent*>(clone.get()); REQUIRE(concrete != nullptr);
        concrete->element_id = Salix::SimpleGuid::from_value(500); concrete->parent_id = Salix::SimpleGuid::from_value(600);
        CHECK(source.element_id == Salix::SimpleGuid::from_value(50)); CHECK(source.parent_id == Salix::SimpleGuid::from_value(60));
    }
    // QA-006 contract: Virtual base inspection must still expose the purge event's type, name and Editor category.
    TEST_CASE("base reference dispatch preserves purge type name and editor category") {
        Salix::BeforeElementPurgedEvent event({}, {}); Salix::IEvent& base = event;
        CHECK(base.get_event_type() == Salix::EventType::BeforeElementPurged);
        CHECK(std::string(base.get_name()) == "BeforeElementPurged");
        CHECK(base.get_category_flags() == static_cast<int>(Salix::EventCategory::Editor));
    }
    // QA-006 contract: Changing the handled flag is orthogonal to both GUID payload values.
    TEST_CASE("handled state changes do not mutate purge payload identifiers") {
        Salix::BeforeElementPurgedEvent event(Salix::SimpleGuid::from_value(70), Salix::SimpleGuid::from_value(80));
        event.handled = true; event.handled = false;
        CHECK(event.element_id == Salix::SimpleGuid::from_value(70)); CHECK(event.parent_id == Salix::SimpleGuid::from_value(80));
    }
    // QA-006 contract: Derived/default string representation must stay stable when IDs change.
    TEST_CASE("string representation remains stable after payload retargeting") {
        Salix::BeforeElementPurgedEvent event({}, {});
        event.element_id = Salix::SimpleGuid::from_value(90); event.parent_id = Salix::SimpleGuid::from_value(91);
        CHECK(event.to_string() == "BeforeElementPurged");
    }
    // QA-006 contract: Two separately created purge notifications must not share mutable identifier storage.
    TEST_CASE("separate purge events own independent identifier values") {
        Salix::BeforeElementPurgedEvent first(Salix::SimpleGuid::from_value(100), Salix::SimpleGuid::from_value(200));
        Salix::BeforeElementPurgedEvent second = first; second.element_id = Salix::SimpleGuid::from_value(101);
        CHECK(first.element_id == Salix::SimpleGuid::from_value(100)); CHECK(second.element_id == Salix::SimpleGuid::from_value(101));
        CHECK(first.parent_id == second.parent_id);
    }
    // QA-006 contract: Self-assignment must preserve IDs and handled state without accidental clearing.
    TEST_CASE("self assignment preserves purge payload and handled state") {
        Salix::BeforeElementPurgedEvent event(Salix::SimpleGuid::from_value(111), Salix::SimpleGuid::from_value(222));
        event.handled = true; event = event;
        CHECK(event.element_id == Salix::SimpleGuid::from_value(111)); CHECK(event.parent_id == Salix::SimpleGuid::from_value(222)); CHECK(event.handled);
    }
}

TEST_SUITE("Salix::events::BeforeEntityPurgedEventBatch1047") {
    // QA-006 contract: BeforeEntityPurgedEvent borrows the exact Entity pointer supplied at construction; it does not own the Entity.
    TEST_CASE("event preserves the exact entity pointer supplied at construction") {
        Salix::Entity entity;
        Salix::BeforeEntityPurgedEvent event(&entity);
        CHECK(event.entity == &entity);
    }

    // QA-006 contract: A null Entity pointer is a meaningful payload for robustness testing and must not alter event metadata.
    TEST_CASE("event deliberately supports a null entity payload without changing metadata") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK(event.entity == nullptr);
        CHECK(event.get_event_type() == Salix::EventType::BeforeEntityPurged);
        CHECK(std::string(event.get_name()) == "BeforeEntityPurged");
    }

    // QA-006 contract: The concrete static and virtual type IDs must agree for BeforeEntityPurged routing.
    TEST_CASE("static and virtual event type identities agree") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK(Salix::BeforeEntityPurgedEvent::get_static_type() == Salix::EventType::BeforeEntityPurged);
        CHECK(event.get_event_type() == Salix::BeforeEntityPurgedEvent::get_static_type());
    }

    // QA-006 contract: Default stringification uses the stable BeforeEntityPurged class name.
    TEST_CASE("default event string representation uses the concrete event name") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK(std::string(event.get_name()) == "BeforeEntityPurged");
        CHECK(event.to_string() == "BeforeEntityPurged");
    }

    // QA-006 contract: Entity-purge notifications belong to the Editor category alone.
    TEST_CASE("event exposes exactly the editor category flag") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK(event.get_category_flags() == static_cast<int>(Salix::EventCategory::Editor));
    }

    // QA-006 contract: Category helpers must classify entity purge as Editor, not as ordinary Input.
    TEST_CASE("category helpers classify purge notification as editor only") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK(event.is_in_category(Salix::EventCategory::Editor));
        CHECK_FALSE(event.is_application_event());
        CHECK_FALSE(event.is_input_event());
        CHECK_FALSE(event.is_keyboard_event());
        CHECK_FALSE(event.is_mouse_event());
        CHECK_FALSE(event.is_mouse_button_event());
    }

    // QA-006 contract: Cloning retains the same borrowed Entity pointer and concrete event class.
    TEST_CASE("clone preserves concrete type and entity pointer payload") {
        Salix::Entity entity;
        Salix::BeforeEntityPurgedEvent source(&entity);
        std::unique_ptr<Salix::IEvent> clone = source.clone();
        REQUIRE(clone != nullptr);
        auto* concrete = dynamic_cast<Salix::BeforeEntityPurgedEvent*>(clone.get());
        REQUIRE(concrete != nullptr);
        CHECK(concrete->entity == &entity);
        CHECK(concrete->get_event_type() == Salix::EventType::BeforeEntityPurged);
    }

    // QA-006 contract: A cloned event keeps a copied handled flag that can then change independently.
    TEST_CASE("clone copies handled state but remains independently mutable") {
        Salix::BeforeEntityPurgedEvent source(nullptr);
        source.handled = true;
        auto clone = source.clone();
        REQUIRE(clone != nullptr);
        CHECK(clone->handled);
        clone->handled = false;
        CHECK(source.handled);
        CHECK_FALSE(clone->handled);
    }

    // QA-006 contract: Non-SDL editor notifications inherit null native-pointer behavior from IEvent.
    TEST_CASE("event inherits null native handle contract for non-native editor events") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        Salix::IEvent* base = &event;
        CHECK(base->get_native_handle() == nullptr);
    }

    // QA-006 contract: Entity-purge notifications keep the neutral nonblocking default.
    TEST_CASE("editor purge event uses default nonblocking contract") {
        Salix::BeforeEntityPurgedEvent event(nullptr);
        CHECK_FALSE(event.should_block());
        event.set_block(true);
        CHECK_FALSE(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }
}


TEST_SUITE("Salix::events::BeforeEntityPurgedEventBatch2047") {
    // QA-006 contract: A caller may retarget the non-owning pointer without modifying event class metadata.
    TEST_CASE("entity payload pointer can be retargeted after construction") {
        Salix::Entity first; Salix::Entity second; Salix::BeforeEntityPurgedEvent event(&first); event.entity = &second; CHECK(event.entity == &second);
    }
    // QA-006 contract: Copy construction retains the pointer value and handled bit, not a deep copy of Entity.
    TEST_CASE("copy construction preserves entity pointer and handled state") {
        Salix::Entity entity; Salix::BeforeEntityPurgedEvent source(&entity); source.handled = true;
        Salix::BeforeEntityPurgedEvent copy(source); CHECK(copy.entity == &entity); CHECK(copy.handled);
    }
    // QA-006 contract: Copy assignment replaces the borrowed pointer and handled state in the receiving notification.
    TEST_CASE("copy assignment replaces entity pointer and handled state") {
        Salix::Entity first; Salix::Entity second; Salix::BeforeEntityPurgedEvent source(&first); source.handled = true;
        Salix::BeforeEntityPurgedEvent destination(&second); destination = source; CHECK(destination.entity == &first); CHECK(destination.handled);
    }
    // QA-006 contract: Cloning a null pointer payload is safe and preserves the explicit absence of an Entity.
    TEST_CASE("clone preserves an explicit null entity payload") {
        Salix::BeforeEntityPurgedEvent source(nullptr); auto clone = source.clone(); REQUIRE(clone != nullptr);
        auto* concrete = dynamic_cast<Salix::BeforeEntityPurgedEvent*>(clone.get()); REQUIRE(concrete != nullptr); CHECK(concrete->entity == nullptr);
    }
    // QA-006 contract: Retargeting the clone's pointer does not change the source event's borrowed pointer.
    TEST_CASE("retargeting cloned entity pointer does not alter source event") {
        Salix::Entity first; Salix::Entity second; Salix::BeforeEntityPurgedEvent source(&first);
        auto clone = source.clone(); auto* concrete = dynamic_cast<Salix::BeforeEntityPurgedEvent*>(clone.get()); REQUIRE(concrete != nullptr);
        concrete->entity = &second; CHECK(source.entity == &first); CHECK(concrete->entity == &second);
    }
    // QA-006 contract: Base-reference virtual dispatch still identifies a concrete entity-purge notification.
    TEST_CASE("base reference dispatch preserves entity purge metadata") {
        Salix::BeforeEntityPurgedEvent event(nullptr); Salix::IEvent& base = event;
        CHECK(base.get_event_type() == Salix::EventType::BeforeEntityPurged); CHECK(std::string(base.get_name()) == "BeforeEntityPurged");
        CHECK(base.get_category_flags() == static_cast<int>(Salix::EventCategory::Editor));
    }
    // QA-006 contract: Marking handled does not clear or replace the borrowed Entity payload.
    TEST_CASE("handled state remains independent from entity pointer payload") {
        Salix::Entity entity; Salix::BeforeEntityPurgedEvent event(&entity); event.handled = true; CHECK(event.entity == &entity);
        event.handled = false; CHECK(event.entity == &entity);
    }
    // QA-006 contract: Two notifications can borrow one Entity yet track handled flags independently.
    TEST_CASE("two purge events may reference the same entity while tracking handled state separately") {
        Salix::Entity entity; Salix::BeforeEntityPurgedEvent first(&entity); Salix::BeforeEntityPurgedEvent second(&entity);
        first.handled = true; CHECK(first.entity == second.entity); CHECK(first.handled); CHECK_FALSE(second.handled);
    }
    // QA-006 contract: Self-assignment preserves the borrowed pointer and handled bit.
    TEST_CASE("self assignment preserves entity pointer and handled state") {
        Salix::Entity entity; Salix::BeforeEntityPurgedEvent event(&entity); event.handled = true; event = event; CHECK(event.entity == &entity); CHECK(event.handled);
    }
    // QA-006 contract: The event name remains stable even if its pointer payload changes.
    TEST_CASE("string representation remains stable after entity pointer changes") {
        Salix::Entity entity; Salix::BeforeEntityPurgedEvent event(nullptr); event.entity = &entity; CHECK(event.to_string() == "BeforeEntityPurged");
        event.entity = nullptr; CHECK(event.to_string() == "BeforeEntityPurged");
    }
}

TEST_SUITE("Salix::events::IEventBatch6547") {
    // QA-006 contract: Zero category mask must not satisfy any concrete IEvent membership helper.
    TEST_CASE("batch6547 zero category flags match no helper category") {
        Batch1347Event event(Salix::EventType::None, "None6547", 0);
        CHECK(event.get_category_flags() == 0);
        CHECK_FALSE(event.is_application_event());
        CHECK_FALSE(event.is_input_event());
        CHECK_FALSE(event.is_keyboard_event());
        CHECK_FALSE(event.is_mouse_event());
        CHECK_FALSE(event.is_mouse_button_event());
    }

    // QA-006 contract: Application and Input flags can coexist without rewriting one another.
    TEST_CASE("batch6547 application and input flags may coexist") {
        const int flags = Salix::EventCategory::Application | Salix::EventCategory::Input;
        Batch1347Event event(Salix::EventType::AppTick, "Combined6547", flags);
        CHECK(event.is_application_event());
        CHECK(event.is_input_event());
        CHECK_FALSE(event.is_keyboard_event());
    }

    // QA-006 contract: Mouse and MouseButton flags together make both relevant helper predicates true.
    TEST_CASE("batch6547 mouse and mouse button flags drive both helper predicates") {
        const int flags = Salix::EventCategory::Mouse | Salix::EventCategory::MouseButton;
        Batch1347Event event(Salix::EventType::MouseButtonPressed, "Mouse6547", flags);
        CHECK(event.is_mouse_event());
        CHECK(event.is_mouse_button_event());
        CHECK_FALSE(event.is_application_event());
    }

    // QA-006 contract: Without an override, native-event access stays null in a generic synthetic event.
    TEST_CASE("batch6547 default native handle remains null") {
        Batch1347DefaultEvent event;
        CHECK(event.get_native_handle() == nullptr);
    }

    // QA-006 contract: Without an override, set_block remains inert even when called with true.
    TEST_CASE("batch6547 default block setter remains a no op") {
        Batch1347DefaultEvent event;
        CHECK_FALSE(event.should_block());
        event.set_block(true);
        CHECK_FALSE(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: A custom blocking override must support both true and false transitions.
    TEST_CASE("batch6547 custom block implementation roundtrips both states") {
        Batch1347Event event;
        event.set_block(true);
        REQUIRE(event.should_block());
        event.set_block(false);
        CHECK_FALSE(event.should_block());
    }

    // QA-006 contract: A custom native-handle override transports exactly the caller's pointer rather than a synthesized address.
    TEST_CASE("batch6547 custom native handle transports exact pointer") {
        Batch1347Event event;
        int payload = 6547;
        event.set_native_handle(&payload);
        CHECK(event.get_native_handle() == &payload);
    }

    // QA-006 contract: Polymorphic cloning preserves custom metadata and handled-state value semantics.
    TEST_CASE("batch6547 clone preserves custom type name flags and handled state") {
        Batch1347Event source(
            Salix::EventType::EditorElementSelected,
            "Clone6547",
            Salix::EventCategory::Editor | Salix::EventCategory::Input);
        source.handled = true;
        auto clone = source.clone();
        REQUIRE(clone != nullptr);
        CHECK(clone->get_event_type() == Salix::EventType::EditorElementSelected);
        CHECK(std::string(clone->get_name()) == "Clone6547");
        CHECK(clone->is_in_category(Salix::EventCategory::Editor));
        CHECK(clone->is_input_event());
        CHECK(clone->handled);
    }

    // QA-006 contract: A custom native pointer is copied as pointer identity, not duplicated storage.
    TEST_CASE("batch6547 clone preserves custom native handle identity") {
        Batch1347Event source;
        int payload = 47;
        source.set_native_handle(&payload);
        auto clone = source.clone();
        REQUIRE(clone != nullptr);
        CHECK(clone->get_native_handle() == &payload);
    }

    // QA-006 contract: All category bits must be distinct powers of two for safe independent bitmask composition.
    TEST_CASE("batch6547 event category bit values remain distinct powers of two") {
        CHECK(static_cast<int>(Salix::EventCategory::None) == 0);
        CHECK(static_cast<int>(Salix::EventCategory::Application) == 1);
        CHECK(static_cast<int>(Salix::EventCategory::Input) == 2);
        CHECK(static_cast<int>(Salix::EventCategory::Keyboard) == 4);
        CHECK(static_cast<int>(Salix::EventCategory::Mouse) == 8);
        CHECK(static_cast<int>(Salix::EventCategory::MouseButton) == 16);
        CHECK(static_cast<int>(Salix::EventCategory::MouseAxis) == 32);
        CHECK(static_cast<int>(Salix::EventCategory::Editor) == 64);
    }
}
