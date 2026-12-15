// QA-006: Element owns persistent display name, SimpleGuid and visibility; Entity* is a borrowed runtime back-reference, not serialized.
// MockElement supplies a concrete class identity for the abstract interface. Some cases intentionally control/reset the GUID counter in isolated test scope; avoid treating global counter resets as normal application use.
// Cereal JSON/binary streams test persistent metadata transport only, never deep-serializing a live Entity graph or reattaching runtime owners.
// =================================================================================
// Filename:    src/Tests/SalixEngine/ecs/Element.test.cpp
// Description: Contains unit tests for the base Element class.
// ================================================================================= 

#include <doctest.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Entity.h> // Needed for owner tests
#include <Salix/core/SimpleGuid.h>
#include <memory>
#include <cereal/archives/json.hpp>
#include <sstream>

// A minimal, concrete class that inherits from Element for testing purposes.
class MockElement : public Salix::Element {
public:
    const char* get_class_name() const override { return "MockElement"; }
};

TEST_SUITE("Salix::ecs::Element") {

    // QA-006 teaching: Constructing a basic Element assigns default name, visible state and an auto-generated valid SimpleGuid with no owner.
    TEST_CASE("initializes with correct default values") {
        // ARRANGE
        Salix::SimpleGuid::reset_counter_for_testing();
        MockElement element;

        // ASSERT
        CHECK(element.get_name() == "Element");
        CHECK(element.is_visible() == true);
        CHECK(element.get_owner() == nullptr);
        CHECK(element.get_id().get_value() == 1);
        CHECK(element.get_id().is_valid() == true);
    }

    // QA-006 teaching: Name, visibility, identity and borrowed owner are independently mutable through their public accessors.
    TEST_CASE("getters and setters modify properties correctly") {
        // ARRANGE
        MockElement element;
        Salix::Entity mock_owner;

        // ACT & ASSERT for name
        element.set_name("New Name");
        CHECK(element.get_name() == "New Name");

        // ACT & ASSERT for visibility
        element.set_visibility(false);
        CHECK(element.is_visible() == false);

        // ACT & ASSERT for owner
        element.set_owner(&mock_owner);
        CHECK(element.get_owner() == &mock_owner);

        // ACT & ASSERT for ID
        Salix::SimpleGuid new_id = Salix::SimpleGuid::generate();
        element.set_id(new_id);
        CHECK(element.get_id() == new_id);
    }

    // QA-006 teaching: Base initialize/update/shutdown are safe no-ops for a concrete probe and do not run gameplay logic.
    TEST_CASE("lifecycle methods run without crashing") {
        // ARRANGE
        MockElement element;
        Salix::InitContext context; // Default context is fine

        // ACT & ASSERT: The test passes if these virtual methods can be
        // called on the base class without throwing an exception.
        CHECK_NOTHROW(element.initialize());
        CHECK_NOTHROW(element.on_load(context));
        CHECK_NOTHROW(element.update(0.016f));
        CHECK_NOTHROW(element.shutdown());
    }

    // QA-006 teaching: Serialization restores value metadata through Cereal rather than serializing an active Entity.
    TEST_CASE("can be serialized and deserialized correctly") {
        // ARRANGE
        auto original_element = std::make_unique<MockElement>();
        original_element->set_name("SerializedElement");
        // We'll use the ID it was generated with for the check.
        Salix::SimpleGuid original_id = original_element->get_id();

        std::stringstream ss;

        // ACT (Serialization)
        {
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(*original_element);
        }

        // ACT (Deserialization)
        auto loaded_element = std::make_unique<MockElement>();
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(*loaded_element);
        }

        // ASSERT
        REQUIRE(loaded_element != nullptr);
        CHECK(loaded_element->get_name() == "SerializedElement");
        // The ID should also be restored from the serialized data.
        CHECK(loaded_element->get_id() == original_id);
    }
}

// Component identity, runtime ownership and serialization boundaries.
#include <cereal/archives/binary.hpp>
#include <cstdint>
TEST_SUITE("Salix::ecs::ElementExtended") {
    // QA-006 teaching: Concrete class name remains fixed while an editable Element display name may change.
    TEST_CASE("element class type and user-facing name remain separate identities") {
        MockElement element;
        CHECK(std::string(element.get_class_name()) == "MockElement");
        CHECK(element.get_name() == "Element");
        element.set_name("Changed for Editor");
        CHECK(element.get_name() == "Changed for Editor");
        CHECK(std::string(element.get_class_name()) == "MockElement");
    }

    // QA-006 teaching: Visibility can toggle repeatedly without regenerating or invalidating the component identity.
    TEST_CASE("element visibility can cycle off on off without modifying identity") {
        MockElement element;
        const auto id = element.get_id();
        element.set_visibility(false);
        CHECK_FALSE(element.is_visible());
        element.set_visibility(true);
        CHECK(element.is_visible());
        element.set_visibility(false);
        CHECK_FALSE(element.is_visible());
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: An empty display label remains valid metadata without rewriting get_class_name.
    TEST_CASE("element empty component names can be assigned without losing class information") {
        MockElement element;
        element.set_name("");
        CHECK(element.get_name().empty());
        CHECK(std::string(element.get_class_name()) == "MockElement");
    }

    // QA-006 teaching: set_owner transports and clears a non-owning Entity pointer; ownership remains elsewhere.
    TEST_CASE("element non-owning owner reference can be replaced and cleared") {
        Salix::Entity first, second;
        MockElement component;
        component.set_owner(&first);
        CHECK(component.get_owner() == &first);
        component.set_owner(&second);
        CHECK(component.get_owner() == &second);
        component.set_owner(nullptr);
        CHECK(component.get_owner() == nullptr);
    }

    // QA-006 teaching: Raw ID accessor must view the same underlying GUID storage as the typed public get_id.
    TEST_CASE("element raw ID pointer views same storage as public GUID value") {
        MockElement component;
        const uint64_t* raw = component.get_id_as_ptr();
        REQUIRE(raw != nullptr);
        CHECK(*raw == component.get_id().get_value());
        component.set_id(Salix::SimpleGuid::from_value(900003ULL));
        CHECK(raw == component.get_id_as_ptr());
        CHECK(*raw == 900003ULL);
    }

    // QA-006 teaching: Explicit invalid identifier does not erase authored display name or visibility state.
    TEST_CASE("element setting invalid ID makes component unidentifiable but retains metadata") {
        MockElement component;
        component.set_name("InspectorLabel");
        component.set_id(Salix::SimpleGuid::invalid());
        CHECK_FALSE(component.get_id().is_valid());
        CHECK(component.get_id_as_ptr() != nullptr);
        CHECK(*component.get_id_as_ptr() == 0ULL);
        CHECK(component.get_name() == "InspectorLabel");
    }

    // QA-006 teaching: Virtual lifecycle calls through Element* must dispatch correctly to the concrete implementation.
    TEST_CASE("element virtual lifecycle methods are callable via base element pointer") {
        MockElement component;
        Salix::Element* polymorphic = &component;
        Salix::InitContext context{};
        CHECK_NOTHROW(polymorphic->initialize());
        CHECK_NOTHROW(polymorphic->on_load(context));
        CHECK_NOTHROW(polymorphic->update(-0.25f));
        CHECK_NOTHROW(polymorphic->shutdown());
        CHECK(polymorphic->get_owner() == nullptr);
    }

    // QA-006 teaching: JSON load restores name and GUID but intentionally does not overwrite destination visibility in this serialization contract.
    TEST_CASE("element JSON archive restores name and GUID but retains destination visibility") {
        MockElement original;
        original.set_name("Saved");
        original.set_id(Salix::SimpleGuid::from_value(99113ULL));
        std::stringstream buffer;
        { cereal::JSONOutputArchive out(buffer); out(original); }
        MockElement loaded;
        loaded.set_visibility(false);
        { cereal::JSONInputArchive in(buffer); in(loaded); }
        CHECK(loaded.get_name() == "Saved");
        CHECK(loaded.get_id() == original.get_id());
        CHECK_FALSE(loaded.is_visible());
    }

    // QA-006 teaching: Binary archive restores persistent GUID and display label, not all runtime state.
    TEST_CASE("element binary archive restores GUID and component label") {
        MockElement original;
        original.set_name("BinaryComponent");
        original.set_id(Salix::SimpleGuid::from_value(8190ULL));
        std::stringstream buffer;
        { cereal::BinaryOutputArchive out(buffer); out(original); }
        MockElement loaded;
        { cereal::BinaryInputArchive in(buffer); in(loaded); }
        CHECK(loaded.get_name() == original.get_name());
        CHECK(loaded.get_id() == original.get_id());
    }

    // QA-006 teaching: Serializing cannot capture the live Entity* back-reference; restored component starts unowned.
    TEST_CASE("element serializing a component does not serialize its runtime owner pointer") {
        Salix::Entity parent;
        MockElement original;
        original.set_owner(&parent);
        std::stringstream buffer;
        { cereal::BinaryOutputArchive out(buffer); out(original); }
        MockElement loaded;
        { cereal::BinaryInputArchive in(buffer); in(loaded); }
        CHECK(loaded.get_owner() == nullptr);
        CHECK(original.get_owner() == &parent);
    }
}

// Value and ownership contracts for the existing canonical suite.
#include <cstdint>
namespace { struct LifecycleElement647 : MockElement {
    int initialized=0,loaded=0,updated=0,shut_down=0;
    float delta=0.f;
    void initialize() override {++initialized;}
    void on_load(const Salix::InitContext&) override {++loaded;}
    void update(float dt) override {++updated;delta=dt;}
    void shutdown() override {++shut_down;}
}; }
TEST_SUITE("Salix::ecs::ElementBatch647") {
    // QA-006 teaching: Renaming a component does not issue another auto-generated GUID.
    TEST_CASE("component renaming leaves its generated GUID unchanged") {
        MockElement component;
        const auto identity=component.get_id();
        component.set_name("Renamed");
        CHECK(component.get_id()==identity);
        CHECK(component.get_name()=="Renamed");
    }

    // QA-006 teaching: Two independently created components own distinct GUIDs and do not share Entity owners.
    TEST_CASE("two freshly created components have distinct identifiers and owners") {
        MockElement a,b;
        CHECK(a.get_id()!=b.get_id());
        CHECK(a.get_owner()==nullptr);
        CHECK(b.get_owner()==nullptr);
    }

    // QA-006 teaching: Explicitly setting identity updates the underlying raw ID view immediately.
    TEST_CASE("assigning an explicit identity updates the raw ID view") {
        MockElement element;
        auto* raw=element.get_id_as_ptr();REQUIRE(raw!=nullptr);
        element.set_id(Salix::SimpleGuid::from_value(45321098ULL));
        CHECK(raw==element.get_id_as_ptr());
        CHECK(*raw==45321098ULL);
    }

    // QA-006 teaching: Invalidating GUID preserves independently configured name and visibility.
    TEST_CASE("resetting an element identity to invalid preserves its name and visibility") {
        MockElement element;
        element.set_name("CameraCollision");
        element.set_visibility(false);
        element.set_id(Salix::SimpleGuid::invalid());
        CHECK_FALSE(element.get_id().is_valid());
        CHECK(element.get_name()=="CameraCollision");
        CHECK_FALSE(element.is_visible());
    }

    // QA-006 teaching: Changing owner reference must not change the referenced Entity's own GUID.
    TEST_CASE("reassigning an owner pointer does not modify the owner's GUID") {
        Salix::Entity parent,other;
        const auto first_id=parent.get_id(),second_id=other.get_id();
        MockElement element;
        element.set_owner(&parent);element.set_owner(&other);
        CHECK(element.get_owner()==&other);
        CHECK(parent.get_id()==first_id);
        CHECK(other.get_id()==second_id);
    }

    // QA-006 teaching: Full-width GUID beyond 32 bits roundtrips through JSON without narrowing.
    TEST_CASE("JSON persistence restores an explicit GUID beyond 32 bits") {
        MockElement original;
        original.set_id(Salix::SimpleGuid::from_value((std::uint64_t{1}<<40)+5));
        std::stringstream stream;{cereal::JSONOutputArchive out(stream);out(original);}
        MockElement restored;{cereal::JSONInputArchive in(stream);in(restored);}
        CHECK(restored.get_id()==original.get_id());
    }

    // QA-006 teaching: Binary reconstruction cannot transplant the original owner pointer into the new object's lifetime.
    TEST_CASE("binary persistence does not adopt the original component owner") {
        Salix::Entity owner;
        MockElement original;original.set_owner(&owner);original.set_name("OwnerlessPersist");
        std::stringstream stream;{cereal::BinaryOutputArchive out(stream);out(original);}
        MockElement restored;{cereal::BinaryInputArchive in(stream);in(restored);}
        CHECK(restored.get_owner()==nullptr);
        CHECK(restored.get_name()=="OwnerlessPersist");
    }

    // QA-006 teaching: JSON restoration affects persistent name/ID but not the destination's runtime visibility flag.
    TEST_CASE("JSON loading changes identifier and label but not runtime visibility") {
        MockElement original;original.set_name("Persisted");
        original.set_id(Salix::SimpleGuid::from_value(23003344ULL));
        std::stringstream stream;{cereal::JSONOutputArchive out(stream);out(original);}
        MockElement restored;restored.set_visibility(false);
        {cereal::JSONInputArchive in(stream);in(restored);}
        CHECK(restored.get_id()==original.get_id());
        CHECK(restored.get_name()=="Persisted");
        CHECK_FALSE(restored.is_visible());
    }

    // QA-006 teaching: Derived lifecycle probe must receive calls through the abstract Element dispatch boundary.
    TEST_CASE("lifecycle calls dispatch through base pointer into a derived probe") {
        LifecycleElement647 probe;
        Salix::Element* base=&probe;
        Salix::InitContext context{};
        base->initialize();base->on_load(context);base->update(0.25f);base->shutdown();
        CHECK(probe.initialized==1);
        CHECK(probe.loaded==1);
        CHECK(probe.updated==1);
        CHECK(probe.shut_down==1);
        CHECK(probe.delta==doctest::Approx(0.25f));
    }

    // QA-006 teaching: Repeating a lifecycle sequence cannot regenerate an existing persistent GUID.
    TEST_CASE("a second lifecycle sequence never regenerates the component identifier") {
        LifecycleElement647 probe;
        const auto id=probe.get_id();
        Salix::InitContext context{};
        probe.initialize();probe.update(0.f);probe.on_load(context);probe.shutdown();
        probe.initialize();probe.update(-0.5f);
        CHECK(probe.initialized==2);
        CHECK(probe.updated==2);
        CHECK(probe.get_id()==id);
    }
}

TEST_SUITE("Salix::ecs::ElementBatch947") {
    // QA-006 teaching: Display name mutation never changes the programmatic class-name identity.
    TEST_CASE("display name changes never alter concrete element class name") {
        MockElement element;
        element.set_name("");
        CHECK(std::string(element.get_class_name()) == "MockElement");
        element.set_name("Editor Label");
        CHECK(std::string(element.get_class_name()) == "MockElement");
        CHECK(element.get_name() == "Editor Label");
    }

    // QA-006 teaching: Visibility changes cannot rewrite the borrowed owner pointer, label or GUID.
    TEST_CASE("visibility changes preserve owner name and persistent identity") {
        Salix::Entity owner;
        MockElement element;
        element.set_owner(&owner);
        element.set_name("Renderable");
        const auto id = element.get_id();
        element.set_visibility(false);
        element.set_visibility(true);
        CHECK(element.get_owner() == &owner);
        CHECK(element.get_name() == "Renderable");
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: Const GUID reference remains attached to Element storage when set_id replaces its value.
    TEST_CASE("const GUID reference remains attached to element storage after replacement") {
        MockElement element;
        const Salix::SimpleGuid& observed = element.get_id();
        element.set_id(Salix::SimpleGuid::from_value(424242ULL));
        CHECK(&observed == &element.get_id());
        CHECK(observed.get_value() == 424242ULL);
    }

    // QA-006 teaching: Raw GUID pointer identity remains stable through valid and invalid assignments.
    TEST_CASE("raw GUID pointer stays stable across invalid and valid assignments") {
        MockElement element;
        const std::uint64_t* raw = element.get_id_as_ptr();
        element.set_id(Salix::SimpleGuid::invalid());
        CHECK(raw == element.get_id_as_ptr());
        CHECK(*raw == 0ULL);
        element.set_id(Salix::SimpleGuid::from_value(77ULL));
        CHECK(raw == element.get_id_as_ptr());
        CHECK(*raw == 77ULL);
    }

    // QA-006 teaching: Multiline name text must survive JSON encoding/decoding intact.
    TEST_CASE("JSON persistence preserves multiline component labels") {
        MockElement original;
        original.set_name("Line One\nLine Two\tTabbed");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        MockElement restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_name() == original.get_name());
    }

    // QA-006 teaching: Binary archive stores embedded NUL in std::string label instead of truncating.
    TEST_CASE("binary persistence preserves embedded NUL bytes in component labels") {
        MockElement original;
        const std::string label("A\0B\0C", 5);
        original.set_name(label);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(original); }
        MockElement restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        REQUIRE(restored.get_name().size() == 5);
        CHECK(restored.get_name() == label);
    }

    // QA-006 teaching: Long editor-facing names remain full strings through JSON serialization.
    TEST_CASE("JSON persistence preserves a long editor-facing component label") {
        MockElement original;
        original.set_name(std::string(4096, 'x'));
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        MockElement restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_name().size() == 4096);
        CHECK(restored.get_name() == original.get_name());
    }

    // QA-006 teaching: Base lifecycle no-ops leave all persistent metadata unchanged after repeated invocation.
    TEST_CASE("default lifecycle methods do not mutate element metadata") {
        MockElement element;
        element.set_name("Stable");
        element.set_visibility(false);
        const auto id = element.get_id();
        Salix::InitContext context{};
        element.initialize();
        element.on_load(context);
        element.update(123.0f);
        element.shutdown();
        CHECK(element.get_name() == "Stable");
        CHECK_FALSE(element.is_visible());
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: An invalid GUID sentinel roundtrips as invalid, not silently remapped to a new ID.
    TEST_CASE("serialization roundtrip preserves invalid GUID sentinel") {
        MockElement original;
        original.set_id(Salix::SimpleGuid::invalid());
        original.set_name("No Identity");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        MockElement restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK_FALSE(restored.get_id().is_valid());
        CHECK(restored.get_name() == "No Identity");
    }

    // QA-006 teaching: Clearing an owner pointer does not alter independently persistent Element fields.
    TEST_CASE("runtime owner can be cleared without changing persistent element state") {
        Salix::Entity owner;
        MockElement element;
        element.set_name("Transient Owner");
        element.set_visibility(false);
        const auto id = element.get_id();
        element.set_owner(&owner);
        REQUIRE(element.get_owner() == &owner);
        element.set_owner(nullptr);
        CHECK(element.get_owner() == nullptr);
        CHECK(element.get_name() == "Transient Owner");
        CHECK_FALSE(element.is_visible());
        CHECK(element.get_id() == id);
    }
}

TEST_SUITE("Salix::ecs::ElementBatch6747") {
    // QA-006 teaching: Fresh Elements can toggle visibility without modifying their generated IDs.
    TEST_CASE("batch6747 default visibility toggles without changing generated identity") {
        MockElement element;
        const auto id = element.get_id();
        element.set_visibility(false);
        element.set_visibility(true);
        CHECK(element.is_visible());
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: An explicitly empty name does not clear the owner or identifier.
    TEST_CASE("batch6747 empty name assignment preserves owner and identifier") {
        Salix::Entity owner;
        MockElement element;
        element.set_owner(&owner);
        const auto id = element.get_id();
        element.set_name("");
        CHECK(element.get_name().empty());
        CHECK(element.get_owner() == &owner);
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: Replacing borrowed owner leaves name/visibility/ID unchanged.
    TEST_CASE("batch6747 owner replacement keeps persistent metadata unchanged") {
        Salix::Entity first;
        Salix::Entity second;
        MockElement element;
        element.set_name("OwnerSwap6747");
        const auto id = element.get_id();
        element.set_owner(&first);
        element.set_owner(&second);
        CHECK(element.get_owner() == &second);
        CHECK(element.get_name() == "OwnerSwap6747");
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: Invalid GUID assignment cannot change concrete class identity or display name.
    TEST_CASE("batch6747 invalid identifier assignment preserves class and display names") {
        MockElement element;
        element.set_name("Invalid6747");
        element.set_id(Salix::SimpleGuid::invalid());
        CHECK_FALSE(element.get_id().is_valid());
        CHECK(element.get_name() == "Invalid6747");
        CHECK(std::string(element.get_class_name()) == "MockElement");
    }

    // QA-006 teaching: Raw ID pointer observes repeated assigned IDs without changing its storage address.
    TEST_CASE("batch6747 raw identifier pointer observes repeated replacements") {
        MockElement element;
        const auto* raw = element.get_id_as_ptr();
        element.set_id(Salix::SimpleGuid::from_value(6747001ULL));
        REQUIRE(raw == element.get_id_as_ptr());
        CHECK(*raw == 6747001ULL);
        element.set_id(Salix::SimpleGuid::from_value(6747002ULL));
        CHECK(*raw == 6747002ULL);
    }

    // QA-006 teaching: Signed update deltas are ignored by the base lifecycle and leave metadata untouched.
    TEST_CASE("batch6747 signed update sequence leaves every metadata field untouched") {
        Salix::Entity owner;
        MockElement element;
        element.set_owner(&owner);
        element.set_name("Update6747");
        element.set_visibility(false);
        const auto id = element.get_id();
        element.update(-67.47f);
        element.update(0.0f);
        element.update(67.47f);
        CHECK(element.get_owner() == &owner);
        CHECK(element.get_name() == "Update6747");
        CHECK_FALSE(element.is_visible());
        CHECK(element.get_id() == id);
    }

    // QA-006 teaching: Lifecycle operations must not revalidate an explicitly invalid GUID.
    TEST_CASE("batch6747 lifecycle sequence preserves explicitly invalid identifier") {
        MockElement element;
        element.set_id(Salix::SimpleGuid::invalid());
        Salix::InitContext context{};
        element.initialize();
        element.on_load(context);
        element.update(6.747f);
        element.shutdown();
        CHECK_FALSE(element.get_id().is_valid());
    }

    // QA-006 teaching: JSON roundtrip preserves both an empty name and invalid persistent ID.
    TEST_CASE("batch6747 JSON roundtrip preserves empty name and invalid identifier") {
        MockElement source;
        source.set_name("");
        source.set_id(Salix::SimpleGuid::invalid());
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        MockElement restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_name().empty());
        CHECK_FALSE(restored.get_id().is_valid());
    }

    // QA-006 teaching: Loading a component from JSON must not reconstruct the source Entity owner pointer.
    TEST_CASE("batch6747 JSON load never restores runtime owner pointer") {
        Salix::Entity owner;
        MockElement source;
        source.set_owner(&owner);
        source.set_name("RuntimeOwner6747");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        MockElement restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_owner() == nullptr);
        CHECK(restored.get_name() == "RuntimeOwner6747");
    }

    // QA-006 teaching: Two elements retain independent owners, visibility flags and names.
    TEST_CASE("batch6747 separate elements keep owner visibility and names independent") {
        Salix::Entity owner;
        MockElement first;
        MockElement second;
        first.set_owner(&owner);
        first.set_visibility(false);
        first.set_name("First6747");
        CHECK(second.get_owner() == nullptr);
        CHECK(second.is_visible());
        CHECK(second.get_name() == "Element");
        CHECK(first.get_name() == "First6747");
    }
}
