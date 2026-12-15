// QA-006: ScriptFactory is a process-wide std::map of exact script names to deferred std::function creators. Individual tests use batch-prefixed keys to avoid colliding in the shared singleton registry.
// create_script invokes the currently registered callback and transfers its returned unique_ptr<ScriptElement> to the caller, not to the factory; missing keys return null.
// Empty std::function and throwing creators deliberately propagate standard exceptions. Caller-owned instances survive later replacement of their registry mappings; this is NOT DLL loading or thread-safety validation.
#include <doctest.h>
#include <Salix/scripting/ScriptFactory.h>
#include <Salix/ecs/ScriptElement.h>
#include <memory>
#include <string>
#include <functional>
#include <stdexcept>

namespace {
class Batch1047ScriptA : public Salix::ScriptElement {
public:
    const char* get_class_name() const override { return "Batch1047ScriptA"; }
};

class Batch1047ScriptB : public Salix::ScriptElement {
public:
    const char* get_class_name() const override { return "Batch1047ScriptB"; }
};
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch1047") {
    // QA-006 teaching: Two get() calls must return one process-wide registry instance; no fresh factory state is created per caller.
    TEST_CASE("get returns the same process-wide factory instance") {
        auto& first = Salix::ScriptFactory::get();
        auto& second = Salix::ScriptFactory::get();
        CHECK(&first == &second);
    }

    // QA-006 teaching: Missing exact key returns nullptr instead of constructing a generic ScriptElement.
    TEST_CASE("creating an unregistered script name returns null") {
        auto created = Salix::ScriptFactory::get().create_script("Batch1047::missing-never-registered");
        CHECK(created == nullptr);
    }

    // QA-006 teaching: Registered callback determines the derived dynamic type returned through ScriptElement ownership.
    TEST_CASE("registered creator produces the requested concrete script type") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::A", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto created = factory.create_script("Batch1047::A");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(created.get()) != nullptr);
        CHECK(std::string(created->get_class_name()) == "Batch1047ScriptA");
    }

    // QA-006 teaching: Every create call runs the callback and produces a separately owned script so changing one object does not change the other.
    TEST_CASE("each create call invokes the creator and returns independent ownership") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::independent", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto first = factory.create_script("Batch1047::independent");
        auto second = factory.create_script("Batch1047::independent");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
        first->set_name("First");
        second->set_name("Second");
        CHECK(first->get_name() == "First");
        CHECK(second->get_name() == "Second");
    }

    // QA-006 teaching: register_script only stores the callable; construction side effects must be deferred until create_script.
    TEST_CASE("registration stores creator without invoking it until creation") {
        auto calls = std::make_shared<int>(0);
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::deferred", [calls] {
            ++(*calls);
            return std::make_unique<Batch1047ScriptA>();
        });
        CHECK(*calls == 0);
        auto first = factory.create_script("Batch1047::deferred");
        CHECK(*calls == 1);
        auto second = factory.create_script("Batch1047::deferred");
        CHECK(*calls == 2);
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
    }

    // QA-006 teaching: Replacing an existing exact key changes its callback for subsequent lookup.
    TEST_CASE("registering an existing name replaces its creator") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        REQUIRE(dynamic_cast<Batch1047ScriptA*>(factory.create_script("Batch1047::replace").get()) != nullptr);
        factory.register_script("Batch1047::replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto replaced = factory.create_script("Batch1047::replace");
        REQUIRE(replaced != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(replaced.get()) != nullptr);
    }

    // QA-006 teaching: Script keys are case sensitive map keys, so mismatched letter case must not resolve another registration.
    TEST_CASE("script registration names remain case sensitive") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::CaseSensitive", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch1047::casesensitive") == nullptr);
        CHECK(factory.create_script("BATCH1047::CASESENSITIVE") == nullptr);
        CHECK(factory.create_script("Batch1047::CaseSensitive") != nullptr);
    }

    // QA-006 teaching: An empty string is an explicit exact key if deliberately registered, not an automatic missing-key sentinel.
    TEST_CASE("empty string is a valid explicit registration key") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto created = factory.create_script("");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: A creator's explicit nullptr result is returned as null; the registry cannot manufacture an instance.
    TEST_CASE("factory propagates a creator that deliberately returns null") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script(
            "Batch1047::null-result",
            []() -> std::unique_ptr<Salix::ScriptElement> { return nullptr; });
        CHECK(factory.create_script("Batch1047::null-result") == nullptr);
    }

    // QA-006 teaching: Different keys must retain distinct creator callbacks without overwriting each other.
    TEST_CASE("different registered names retain independent creator mappings") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1047::map-A", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch1047::map-B", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto a = factory.create_script("Batch1047::map-A");
        auto b = factory.create_script("Batch1047::map-B");
        REQUIRE(a != nullptr);
        REQUIRE(b != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(a.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(b.get()) != nullptr);
    }
}

namespace {
class Batch1847ScriptA : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch1847ScriptA"; }
};
class Batch1847ScriptB : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch1847ScriptB"; }
};
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch1847") {
    // QA-006 teaching: Captured state in a stored callable is preserved and observed on every create request.
    TEST_CASE("creator may capture shared state and observe every factory invocation") {
        auto calls = std::make_shared<int>(0);
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::capture", [calls]{ ++*calls; return std::make_unique<Batch1847ScriptA>(); });
        CHECK(*calls == 0); factory.create_script("Batch1847::capture"); factory.create_script("Batch1847::capture"); CHECK(*calls == 2);
    }

    // QA-006 teaching: A creator may configure inherited ScriptElement metadata before transferring unique_ptr ownership.
    TEST_CASE("creator can initialize returned script state before ownership is transferred") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::initialized", []{ auto p=std::make_unique<Batch1847ScriptA>(); p->set_name("Configured"); return p; });
        auto created = factory.create_script("Batch1847::initialized");
        REQUIRE(created != nullptr); CHECK(created->get_name() == "Configured");
    }

    // QA-006 teaching: A creator exception must propagate to the requesting caller, not be misreported as missing key.
    TEST_CASE("creator exceptions propagate to caller rather than being converted to null") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::throws", []() -> std::unique_ptr<Salix::ScriptElement> { throw std::runtime_error("creator failure"); });
        CHECK_THROWS_AS(factory.create_script("Batch1847::throws"), std::runtime_error);
    }

    // QA-006 teaching: An empty std::function is a registered but noncallable entry and must retain standard bad_function_call behavior.
    TEST_CASE("empty std function creator preserves standard bad function call behavior") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::empty-function", Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script("Batch1847::empty-function"), std::bad_function_call);
    }

    // QA-006 teaching: Leading/trailing whitespace is part of the exact key and cannot be trimmed at the factory boundary.
    TEST_CASE("registration keys preserve leading and trailing whitespace exactly") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script(" Batch1847::spaced ", []{ return std::make_unique<Batch1847ScriptA>(); });
        CHECK(factory.create_script(" Batch1847::spaced ") != nullptr);
        CHECK(factory.create_script("Batch1847::spaced") == nullptr);
    }

    // QA-006 teaching: Punctuation is permitted in script identifiers and must survive exact key lookup.
    TEST_CASE("punctuation-rich registration keys remain exact map keys") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch1847::player/controller-v2.test";
        factory.register_script(key, []{ return std::make_unique<Batch1847ScriptB>(); });
        auto created = factory.create_script(key);
        REQUIRE(created != nullptr); CHECK(dynamic_cast<Batch1847ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Names sharing prefixes are distinct entries, not wildcard or namespace fallback matches.
    TEST_CASE("prefix-related script names remain independent registrations") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::Prefix", []{ return std::make_unique<Batch1847ScriptA>(); });
        factory.register_script("Batch1847::PrefixLong", []{ return std::make_unique<Batch1847ScriptB>(); });
        CHECK(dynamic_cast<Batch1847ScriptA*>(factory.create_script("Batch1847::Prefix").get()) != nullptr);
        CHECK(dynamic_cast<Batch1847ScriptB*>(factory.create_script("Batch1847::PrefixLong").get()) != nullptr);
    }

    // QA-006 teaching: Replacing one script key must not change the creator registered under a separate key.
    TEST_CASE("replacing one creator does not alter another registered mapping") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::replace-one", []{ return std::make_unique<Batch1847ScriptA>(); });
        factory.register_script("Batch1847::stable", []{ return std::make_unique<Batch1847ScriptA>(); });
        factory.register_script("Batch1847::replace-one", []{ return std::make_unique<Batch1847ScriptB>(); });
        CHECK(dynamic_cast<Batch1847ScriptB*>(factory.create_script("Batch1847::replace-one").get()) != nullptr);
        CHECK(dynamic_cast<Batch1847ScriptA*>(factory.create_script("Batch1847::stable").get()) != nullptr);
    }

    // QA-006 teaching: Deleting a created instance must not unregister or consume its creator for a subsequent request.
    TEST_CASE("destroying one created script never consumes its registration") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::repeat-after-destroy", []{ return std::make_unique<Batch1847ScriptA>(); });
        { auto first = factory.create_script("Batch1847::repeat-after-destroy"); REQUIRE(first != nullptr); }
        auto second = factory.create_script("Batch1847::repeat-after-destroy");
        REQUIRE(second != nullptr); CHECK(dynamic_cast<Batch1847ScriptA*>(second.get()) != nullptr);
    }

    // QA-006 teaching: Replacing the factory callback changes future dynamic type but cannot mutate an existing caller-owned script.
    TEST_CASE("replacement changes future dynamic type without affecting already created instance") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch1847::future-type", []{ return std::make_unique<Batch1847ScriptA>(); });
        auto old_instance = factory.create_script("Batch1847::future-type");
        factory.register_script("Batch1847::future-type", []{ return std::make_unique<Batch1847ScriptB>(); });
        auto new_instance = factory.create_script("Batch1847::future-type");
        REQUIRE(old_instance != nullptr); REQUIRE(new_instance != nullptr);
        CHECK(dynamic_cast<Batch1847ScriptA*>(old_instance.get()) != nullptr);
        CHECK(dynamic_cast<Batch1847ScriptB*>(new_instance.get()) != nullptr);
    }
}

namespace {
class Batch2147ScriptA : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch2147ScriptA"; }
};
class Batch2147ScriptB : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch2147ScriptB"; }
};
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch2147") {
    // QA-006 teaching: Later batches still observe the same singleton address, confirming no reset after earlier registration.
    TEST_CASE("batch2147 singleton accessor returns the same factory object") {
        CHECK(&Salix::ScriptFactory::get()==&Salix::ScriptFactory::get());
    }
    // QA-006 teaching: Repeated unknown-key requests return null and do not install an implicit default registration.
    TEST_CASE("batch2147 missing script lookup remains null across repeated attempts") {
        auto& f=Salix::ScriptFactory::get(); CHECK(f.create_script("Batch2147::never-registered")==nullptr); CHECK(f.create_script("Batch2147::never-registered")==nullptr);
    }
    // QA-006 teaching: Repeated creation invokes callable each time to allocate independently owned objects.
    TEST_CASE("batch2147 registered creator produces a fresh object on each request") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::fresh",[]{return std::make_unique<Batch2147ScriptA>();});
        auto a=f.create_script("Batch2147::fresh"); auto b=f.create_script("Batch2147::fresh"); REQUIRE(a!=nullptr); REQUIRE(b!=nullptr); CHECK(a.get()!=b.get());
    }
    // QA-006 teaching: Two separate registration names return their respectively configured concrete ScriptElement types.
    TEST_CASE("batch2147 separate registration keys produce requested dynamic types") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::A",[]{return std::make_unique<Batch2147ScriptA>();}); f.register_script("Batch2147::B",[]{return std::make_unique<Batch2147ScriptB>();});
        CHECK(dynamic_cast<Batch2147ScriptA*>(f.create_script("Batch2147::A").get())!=nullptr); CHECK(dynamic_cast<Batch2147ScriptB*>(f.create_script("Batch2147::B").get())!=nullptr);
    }
    // QA-006 teaching: Case-folding is never performed on registered names in this std::map.
    TEST_CASE("batch2147 registrations remain case sensitive") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::Case",[]{return std::make_unique<Batch2147ScriptA>();});
        CHECK(f.create_script("Batch2147::Case")!=nullptr); CHECK(f.create_script("batch2147::case")==nullptr);
    }
    // QA-006 teaching: Empty key remains a valid explicit registration and can be looked up exactly.
    TEST_CASE("batch2147 empty string is a valid exact registration key") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("",[]{return std::make_unique<Batch2147ScriptA>();}); CHECK(f.create_script("")!=nullptr);
    }
    // QA-006 teaching: Replacing a callback affects only future create_script requests; prior unique_ptr ownership is unchanged.
    TEST_CASE("batch2147 replacing creator changes only future instances") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::replace",[]{return std::make_unique<Batch2147ScriptA>();}); auto old=f.create_script("Batch2147::replace");
        f.register_script("Batch2147::replace",[]{return std::make_unique<Batch2147ScriptB>();}); auto current=f.create_script("Batch2147::replace");
        REQUIRE(old!=nullptr); REQUIRE(current!=nullptr); CHECK(dynamic_cast<Batch2147ScriptA*>(old.get())!=nullptr); CHECK(dynamic_cast<Batch2147ScriptB*>(current.get())!=nullptr);
    }
    // QA-006 teaching: An explicit null-returning callback stays installed even though each request produces nullptr.
    TEST_CASE("batch2147 creator can return null and registration remains present") {
        auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::null",[]()->std::unique_ptr<Salix::ScriptElement>{return nullptr;}); CHECK(f.create_script("Batch2147::null")==nullptr); CHECK(f.create_script("Batch2147::null")==nullptr);
    }
    // QA-006 teaching: Captured invocation count advances only when create_script actually invokes the callback.
    TEST_CASE("batch2147 creator capture state advances only when script is requested") {
        auto calls=std::make_shared<int>(0); auto& f=Salix::ScriptFactory::get(); f.register_script("Batch2147::calls",[calls]{++*calls; return std::make_unique<Batch2147ScriptA>();});
        CHECK(*calls==0); f.create_script("Batch2147::calls"); CHECK(*calls==1); f.create_script("Batch2147::calls"); CHECK(*calls==2);
    }
    // QA-006 teaching: Slash, colon and punctuation are literal key characters, not filesystem path normalization.
    TEST_CASE("batch2147 punctuation and path separators remain exact registration key characters") {
        auto& f=Salix::ScriptFactory::get(); const std::string key="Batch2147::scripts/player.controller-v3"; f.register_script(key,[]{return std::make_unique<Batch2147ScriptB>();});
        CHECK(f.create_script(key)!=nullptr); CHECK(f.create_script("Batch2147::scripts/player/controller-v3")==nullptr);
    }
}


#include <vector>
#include <Salix/core/SimpleGuid.h>

namespace {
class Batch3047ScriptA : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch3047ScriptA"; }
};
class Batch3047ScriptB : public Salix::ScriptElement {
public: const char* get_class_name() const override { return "Batch3047ScriptB"; }
};
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch3047") {
    // QA-006 teaching: UTF-8 key bytes are carried by std::string and compared exactly, without Unicode normalization.
    TEST_CASE("batch3047 UTF8 registration key is preserved as an exact map key") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = std::string("Batch3047::caf") + "\xC3\xA9" + "-controller";
        factory.register_script(key, [] { return std::make_unique<Batch3047ScriptA>(); });
        auto created = factory.create_script(key);
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch3047ScriptA*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Embedded NUL bytes belong to the key's std::string length and must not truncate to visible prefix.
    TEST_CASE("batch3047 embedded NUL bytes are valid registration key data") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key("Batch3047\0Hidden", 16);
        factory.register_script(key, [] { return std::make_unique<Batch3047ScriptA>(); });
        CHECK(factory.create_script(key) != nullptr);
        CHECK(factory.create_script("Batch3047") == nullptr);
    }

    // QA-006 teaching: Changing to a null-returning callback cannot retroactively invalidate an already constructed script.
    TEST_CASE("batch3047 replacement with null creator affects only future requests") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch3047::replace-null";
        factory.register_script(key, [] { return std::make_unique<Batch3047ScriptA>(); });
        auto existing = factory.create_script(key);
        REQUIRE(existing != nullptr);
        factory.register_script(key, []() -> std::unique_ptr<Salix::ScriptElement> { return nullptr; });
        CHECK(factory.create_script(key) == nullptr);
        CHECK(dynamic_cast<Batch3047ScriptA*>(existing.get()) != nullptr);
    }

    // QA-006 teaching: After a throwing callback, registering a valid replacement must restore successful creation.
    TEST_CASE("batch3047 throwing creator can be replaced by a working creator") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch3047::recover-throw";
        factory.register_script(key, []() -> std::unique_ptr<Salix::ScriptElement> {
            throw std::runtime_error("batch3047");
        });
        CHECK_THROWS_AS(factory.create_script(key), std::runtime_error);
        factory.register_script(key, [] { return std::make_unique<Batch3047ScriptB>(); });
        auto recovered = factory.create_script(key);
        REQUIRE(recovered != nullptr);
        CHECK(dynamic_cast<Batch3047ScriptB*>(recovered.get()) != nullptr);
    }

    // QA-006 teaching: Captured call count can provide distinct per-instance display names while each returned pointer has independent ownership.
    TEST_CASE("batch3047 creator can assign distinct names from captured invocation count") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        const std::string key = "Batch3047::numbered";
        factory.register_script(key, [calls] {
            auto script = std::make_unique<Batch3047ScriptA>();
            script->set_name("Instance" + std::to_string(++*calls));
            return script;
        });
        auto first = factory.create_script(key);
        auto second = factory.create_script(key);
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        CHECK(first->get_name() == "Instance1");
        CHECK(second->get_name() == "Instance2");
    }

    // QA-006 teaching: A trailing slash differentiates otherwise similar script names in an exact lookup table.
    TEST_CASE("batch3047 keys differing only by trailing slash remain independent") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3047::path", [] { return std::make_unique<Batch3047ScriptA>(); });
        factory.register_script("Batch3047::path/", [] { return std::make_unique<Batch3047ScriptB>(); });
        CHECK(dynamic_cast<Batch3047ScriptA*>(factory.create_script("Batch3047::path").get()) != nullptr);
        CHECK(dynamic_cast<Batch3047ScriptB*>(factory.create_script("Batch3047::path/").get()) != nullptr);
    }

    // QA-006 teaching: Calls across different keys occur in request order, not map-key iteration order.
    TEST_CASE("batch3047 creator invocation order follows request order across different keys") {
        auto& factory = Salix::ScriptFactory::get();
        auto order = std::make_shared<std::vector<int>>();
        factory.register_script("Batch3047::order-a", [order] { order->push_back(1); return std::make_unique<Batch3047ScriptA>(); });
        factory.register_script("Batch3047::order-b", [order] { order->push_back(2); return std::make_unique<Batch3047ScriptB>(); });
        factory.create_script("Batch3047::order-b");
        factory.create_script("Batch3047::order-a");
        REQUIRE(order->size() == 2);
        CHECK((*order)[0] == 2);
        CHECK((*order)[1] == 1);
    }

    // QA-006 teaching: Moving a Creator into registration must leave a callable stored in the factory.
    TEST_CASE("batch3047 moved creator remains callable after registration") {
        auto& factory = Salix::ScriptFactory::get();
        Salix::ScriptFactory::Creator creator = [] { return std::make_unique<Batch3047ScriptA>(); };
        factory.register_script("Batch3047::moved-creator", std::move(creator));
        auto created = factory.create_script("Batch3047::moved-creator");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch3047ScriptA*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Registration via one reference to singleton must be visible via another reference.
    TEST_CASE("batch3047 registration through one singleton reference is visible through another") {
        auto& first = Salix::ScriptFactory::get();
        auto& second = Salix::ScriptFactory::get();
        first.register_script("Batch3047::shared-reference", [] { return std::make_unique<Batch3047ScriptB>(); });
        auto created = second.create_script("Batch3047::shared-reference");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch3047ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Factory caller sees script visibility preconfigured by creator instead of a reset to default.
    TEST_CASE("batch3047 creator can preconfigure inherited element visibility before transfer") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3047::hidden", [] {
            auto script = std::make_unique<Batch3047ScriptA>();
            script->set_visibility(false);
            return script;
        });
        auto created = factory.create_script("Batch3047::hidden");
        REQUIRE(created != nullptr);
        CHECK_FALSE(created->is_visible());
    }
}
TEST_SUITE("Salix::scripting::ScriptFactoryBatch3747") {
    // QA-006 teaching: Control-character key data such as newline/tab remains exact std::string content, not tokenized.
    TEST_CASE("batch3747 registration key preserves newline and tab control characters exactly") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch3747::line\n\tkey";
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptA>(); });
        REQUIRE(factory.create_script(key) != nullptr);
        CHECK(factory.create_script("Batch3747::line key") == nullptr);
    }

    // QA-006 teaching: Embedded NUL string key is distinct from an ordinary textual prefix key.
    TEST_CASE("batch3747 registration key preserves embedded null bytes independently from prefix") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key("Batch3747::nul\0suffix", 21);
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptB>(); });
        auto created = factory.create_script(key);
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
        CHECK(factory.create_script("Batch3747::nul") == nullptr);
    }

    // QA-006 teaching: Replacing a valid callback with an empty one affects later requests while existing owned scripts remain valid.
    TEST_CASE("batch3747 replacing working creator with empty function affects future calls only") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch3747::working-to-empty";
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptA>(); });
        auto existing = factory.create_script(key);
        REQUIRE(existing != nullptr);
        factory.register_script(key, Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script(key), std::bad_function_call);
        CHECK(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
    }

    // QA-006 teaching: Replacing an empty callable with a working one repairs the same exact registration key.
    TEST_CASE("batch3747 empty creator mapping can be repaired by later working registration") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch3747::empty-to-working";
        factory.register_script(key, Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script(key), std::bad_function_call);
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptB>(); });
        auto recovered = factory.create_script(key);
        REQUIRE(recovered != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(recovered.get()) != nullptr);
    }

    // QA-006 teaching: Two distinct mappings can intentionally share a captured counter, showing callable state sharing is explicit.
    TEST_CASE("batch3747 two registration keys can share one captured invocation counter") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        auto creator = [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        };
        factory.register_script("Batch3747::shared-A", creator);
        factory.register_script("Batch3747::shared-B", creator);
        factory.create_script("Batch3747::shared-A");
        factory.create_script("Batch3747::shared-B");
        factory.create_script("Batch3747::shared-A");
        CHECK(*calls == 3);
    }

    // QA-006 teaching: Missing-key lookup cannot accidentally invoke another registered creator or change its side effects.
    TEST_CASE("batch3747 missing lookup never invokes unrelated registered creator") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch3747::unrelated", [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        });
        CHECK(factory.create_script("Batch3747::missing") == nullptr);
        CHECK(*calls == 0);
        REQUIRE(factory.create_script("Batch3747::unrelated") != nullptr);
        CHECK(*calls == 1);
    }

    // QA-006 teaching: A creator may request another registered script synchronously; result type comes from delegated mapping.
    TEST_CASE("batch3747 creator can recursively request another registered script") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3747::inner", [] { return std::make_unique<Batch1047ScriptB>(); });
        factory.register_script("Batch3747::outer", [&factory] {
            return factory.create_script("Batch3747::inner");
        });
        auto created = factory.create_script("Batch3747::outer");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: A creator may install another mapping during invocation, visible to later requests but not required beforehand.
    TEST_CASE("batch3747 creator can register a new mapping during invocation") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3747::registrar", [&factory] {
            factory.register_script("Batch3747::registered-during-call", [] {
                return std::make_unique<Batch1047ScriptB>();
            });
            return std::make_unique<Batch1047ScriptA>();
        });
        auto registrar = factory.create_script("Batch3747::registrar");
        REQUIRE(registrar != nullptr);
        auto late = factory.create_script("Batch3747::registered-during-call");
        REQUIRE(late != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(late.get()) != nullptr);
    }

    // QA-006 teaching: Creator can initialize name, visibility and explicit GUID before returning caller ownership.
    TEST_CASE("batch3747 creator can preconfigure name visibility and identifier before transfer") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3747::preconfigured", [] {
            auto script = std::make_unique<Batch1047ScriptA>();
            script->set_name("Configured3747");
            script->set_visibility(false);
            script->set_id(Salix::SimpleGuid::from_value(3747007ULL));
            return script;
        });
        auto created = factory.create_script("Batch3747::preconfigured");
        REQUIRE(created != nullptr);
        CHECK(created->get_name() == "Configured3747");
        CHECK_FALSE(created->is_visible());
        CHECK(created->get_id().get_value() == 3747007ULL);
    }

    // QA-006 teaching: An exception leaves throwing creator registered and its side-effect count visible on repeat calls.
    TEST_CASE("batch3747 repeated throwing creator remains registered after each exception") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch3747::repeat-throw", []() -> std::unique_ptr<Salix::ScriptElement> {
            throw std::runtime_error("Batch3747 repeat");
        });
        CHECK_THROWS_AS(factory.create_script("Batch3747::repeat-throw"), std::runtime_error);
        CHECK_THROWS_AS(factory.create_script("Batch3747::repeat-throw"), std::runtime_error);
    }
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch4147") {
    // QA-006 teaching: Singleton identity remains stable through many independent named batch registrations.
    TEST_CASE("batch4147 singleton accessor returns the same process wide factory") {
        CHECK(&Salix::ScriptFactory::get() == &Salix::ScriptFactory::get());
    }

    // QA-006 teaching: A uniquely absent key remains missing even after many unrelated registrations.
    TEST_CASE("batch4147 missing unique registration key returns null") {
        CHECK(Salix::ScriptFactory::get().create_script("Batch4147::missing-never-registered") == nullptr);
    }

    // QA-006 teaching: Fresh registered callback yields the explicitly expected concrete derived type.
    TEST_CASE("batch4147 registered creator constructs requested concrete script") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::A", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto created = factory.create_script("Batch4147::A");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Repeated requests for same key produce independent unique_ptr objects.
    TEST_CASE("batch4147 repeated creation returns independent ownership") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::independent", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto first = factory.create_script("Batch4147::independent");
        auto second = factory.create_script("Batch4147::independent");
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
    }

    // QA-006 teaching: Replacing registration leaves previously returned object alive and changes only future construction.
    TEST_CASE("batch4147 replacing mapping changes only future creations") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto existing = factory.create_script("Batch4147::replace");
        REQUIRE(existing != nullptr);
        factory.register_script("Batch4147::replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto replaced = factory.create_script("Batch4147::replace");
        REQUIRE(replaced != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(replaced.get()) != nullptr);
    }

    // QA-006 teaching: Creator invocation must be deferred, not triggered by replacing or looking up registration metadata.
    TEST_CASE("batch4147 creator invocation remains deferred until create request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch4147::deferred", [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        });
        CHECK(*calls == 0);
        factory.create_script("Batch4147::deferred");
        factory.create_script("Batch4147::deferred");
        CHECK(*calls == 2);
    }

    // QA-006 teaching: Registered callback may deliberately return nullptr; factory forwards that result unchanged.
    TEST_CASE("batch4147 deliberate null creator result propagates as null") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::null",
            []() -> std::unique_ptr<Salix::ScriptElement> { return nullptr; });
        CHECK(factory.create_script("Batch4147::null") == nullptr);
    }

    // QA-006 teaching: A registered empty callable throws std::bad_function_call on invocation, distinct from missing key.
    TEST_CASE("batch4147 empty creator preserves standard bad function call contract") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::empty", Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script("Batch4147::empty"), std::bad_function_call);
    }

    // QA-006 teaching: Whitespace and punctuation have literal significance; no path parser should alter registration key.
    TEST_CASE("batch4147 registration keys preserve whitespace and punctuation exactly") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = " Batch4147::player/controller-v3 ";
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptB>(); });
        REQUIRE(factory.create_script(key) != nullptr);
        CHECK(factory.create_script("Batch4147::player/controller-v3") == nullptr);
    }

    // QA-006 teaching: A callback can delegate to another named mapping and return that derived script instance.
    TEST_CASE("batch4147 creator can delegate to another registered mapping") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4147::inner", [] { return std::make_unique<Batch1047ScriptB>(); });
        factory.register_script("Batch4147::outer", [&factory] {
            return factory.create_script("Batch4147::inner");
        });
        auto created = factory.create_script("Batch4147::outer");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
    }
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch4547") {
    // QA-006 teaching: Another uniquely missing key cannot damage the persistent factory registry.
    TEST_CASE("batch4547 unique missing registration returns null without affecting factory") {
        auto& factory = Salix::ScriptFactory::get();
        CHECK(factory.create_script("Batch4547::missing-never-registered") == nullptr);
        factory.register_script("Batch4547::after-missing", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch4547::after-missing") != nullptr);
    }

    // QA-006 teaching: Creators may return a script with inherited metadata already configured for use.
    TEST_CASE("batch4547 creator can return preconfigured inherited script metadata") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::preconfigured", [] {
            auto script = std::make_unique<Batch1047ScriptA>();
            script->set_name("Configured4547");
            script->set_visibility(false);
            return script;
        });
        auto created = factory.create_script("Batch4547::preconfigured");
        REQUIRE(created != nullptr);
        CHECK(created->get_name() == "Configured4547");
        CHECK_FALSE(created->is_visible());
    }

    // QA-006 teaching: Counting lambda must run once per request, not once at registration or twice per creation.
    TEST_CASE("batch4547 captured creator counter increments exactly once per creation") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch4547::counter", [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        });
        REQUIRE(factory.create_script("Batch4547::counter") != nullptr);
        REQUIRE(factory.create_script("Batch4547::counter") != nullptr);
        REQUIRE(factory.create_script("Batch4547::counter") != nullptr);
        CHECK(*calls == 3);
    }

    // QA-006 teaching: Replacing a creator must not change dynamic type of an object already held by the caller.
    TEST_CASE("batch4547 replacement leaves previously created object concrete type unchanged") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto old_object = factory.create_script("Batch4547::replace");
        REQUIRE(old_object != nullptr);
        factory.register_script("Batch4547::replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto new_object = factory.create_script("Batch4547::replace");
        REQUIRE(new_object != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(old_object.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(new_object.get()) != nullptr);
    }

    // QA-006 teaching: Replacing an empty callable with a valid one should recover after the earlier exception.
    TEST_CASE("batch4547 empty creator can be repaired after bad function call") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::repair-empty", Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script("Batch4547::repair-empty"), std::bad_function_call);
        factory.register_script("Batch4547::repair-empty", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto recovered = factory.create_script("Batch4547::repair-empty");
        REQUIRE(recovered != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(recovered.get()) != nullptr);
    }

    // QA-006 teaching: Replacing a null-returning creator with a real factory must recover successful instance creation.
    TEST_CASE("batch4547 deliberate null creator can later be replaced with working creator") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::null-then-working",
            []() -> std::unique_ptr<Salix::ScriptElement> { return nullptr; });
        CHECK(factory.create_script("Batch4547::null-then-working") == nullptr);
        factory.register_script("Batch4547::null-then-working", [] { return std::make_unique<Batch1047ScriptA>(); });
        REQUIRE(factory.create_script("Batch4547::null-then-working") != nullptr);
    }

    // QA-006 teaching: Case-distinct keys independently map to their intended types.
    TEST_CASE("batch4547 case distinct registration keys resolve independently") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::Case", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch4547::case", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto upper = factory.create_script("Batch4547::Case");
        auto lower = factory.create_script("Batch4547::case");
        REQUIRE(upper != nullptr); REQUIRE(lower != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(upper.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(lower.get()) != nullptr);
    }

    // QA-006 teaching: Binary zero inside a key must not make it alias the visible string prefix.
    TEST_CASE("batch4547 embedded null registration key remains distinct from visible prefix") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key("Batch4547::nul\0tail", 19);
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptA>(); });
        REQUIRE(factory.create_script(key) != nullptr);
        CHECK(factory.create_script("Batch4547::nul") == nullptr);
    }

    // QA-006 teaching: Registering another mapping inside a callback is permitted and affects a later lookup.
    TEST_CASE("batch4547 creator may register another mapping for a later request") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::registrar", [&factory] {
            factory.register_script("Batch4547::late", [] { return std::make_unique<Batch1047ScriptB>(); });
            return std::make_unique<Batch1047ScriptA>();
        });
        auto registrar = factory.create_script("Batch4547::registrar");
        REQUIRE(registrar != nullptr);
        auto late = factory.create_script("Batch4547::late");
        REQUIRE(late != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(late.get()) != nullptr);
    }

    // QA-006 teaching: Creator failure can be repaired by explicit replacement without resetting the singleton.
    TEST_CASE("batch4547 throwing creator can be replaced with working creator after exception") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4547::throw-then-working",
            []() -> std::unique_ptr<Salix::ScriptElement> { throw std::runtime_error("Batch4547"); });
        CHECK_THROWS_AS(factory.create_script("Batch4547::throw-then-working"), std::runtime_error);
        factory.register_script("Batch4547::throw-then-working", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto recovered = factory.create_script("Batch4547::throw-then-working");
        REQUIRE(recovered != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(recovered.get()) != nullptr);
    }
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch4747") {
    // QA-006 teaching: Whitespace-only script keys remain exact and length-sensitive, not interpreted as absent input.
    TEST_CASE("batch4747 whitespace only registration keys remain length sensitive and exact") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string three_spaces = "   ";
        const std::string two_spaces = "  ";
        factory.register_script(three_spaces, [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script(two_spaces, [] { return std::make_unique<Batch1047ScriptB>(); });
        auto three = factory.create_script(three_spaces);
        auto two = factory.create_script(two_spaces);
        REQUIRE(three != nullptr);
        REQUIRE(two != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(three.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(two.get()) != nullptr);
    }

    // QA-006 teaching: A newline-bearing key is distinct from its prefix without a newline.
    TEST_CASE("batch4747 newline registration key remains distinct from visible prefix") {
        auto& factory = Salix::ScriptFactory::get();
        const std::string key = "Batch4747::line\nbreak";
        factory.register_script(key, [] { return std::make_unique<Batch1047ScriptB>(); });
        REQUIRE(factory.create_script(key) != nullptr);
        CHECK(factory.create_script("Batch4747::line") == nullptr);
    }

    // QA-006 teaching: Captured counter can initialize each newly owned script with a distinct name.
    TEST_CASE("batch4747 captured counter can configure independently named objects per creation") {
        auto& factory = Salix::ScriptFactory::get();
        auto counter = std::make_shared<int>(0);
        factory.register_script("Batch4747::named-sequence", [counter] {
            auto script = std::make_unique<Batch1047ScriptA>();
            script->set_name("Generated4747-" + std::to_string(++*counter));
            return script;
        });
        auto first = factory.create_script("Batch4747::named-sequence");
        auto second = factory.create_script("Batch4747::named-sequence");
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        CHECK(first->get_name() == "Generated4747-1");
        CHECK(second->get_name() == "Generated4747-2");
        CHECK(*counter == 2);
    }

    // QA-006 teaching: A callback returning null is still invoked for each request and increments its own side-effect counter.
    TEST_CASE("batch4747 null returning creator is invoked independently for every request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch4747::counted-null", [calls]() -> std::unique_ptr<Salix::ScriptElement> {
            ++*calls;
            return nullptr;
        });
        CHECK(factory.create_script("Batch4747::counted-null") == nullptr);
        CHECK(factory.create_script("Batch4747::counted-null") == nullptr);
        CHECK(*calls == 2);
    }

    // QA-006 teaching: Throwing callbacks retain observable side effects even when each request fails.
    TEST_CASE("batch4747 throwing creator preserves invocation side effects across failures") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch4747::counted-throw", [calls]() -> std::unique_ptr<Salix::ScriptElement> {
            ++*calls;
            throw std::runtime_error("Batch4747 counted throw");
        });
        CHECK_THROWS_AS(factory.create_script("Batch4747::counted-throw"), std::runtime_error);
        CHECK_THROWS_AS(factory.create_script("Batch4747::counted-throw"), std::runtime_error);
        CHECK(*calls == 2);
    }

    // QA-006 teaching: Replacing a working mapping with an empty callable leaves existing scripts usable but future calls throw.
    TEST_CASE("batch4747 replacing working creator with empty creator affects only future requests") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4747::working-to-empty", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto existing = factory.create_script("Batch4747::working-to-empty");
        REQUIRE(existing != nullptr);
        factory.register_script("Batch4747::working-to-empty", Salix::ScriptFactory::Creator{});
        CHECK_THROWS_AS(factory.create_script("Batch4747::working-to-empty"), std::bad_function_call);
        CHECK(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
    }

    // QA-006 teaching: After several replacements only the final callback is used for future requests.
    TEST_CASE("batch4747 three creator replacements retain only final mapping for future request") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4747::triple-replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch4747::triple-replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        factory.register_script("Batch4747::triple-replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto created = factory.create_script("Batch4747::triple-replace");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(created.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) == nullptr);
    }

    // QA-006 teaching: Two-level delegation can resolve another registered creator's concrete type without copying a global script.
    TEST_CASE("batch4747 two level creator delegation resolves final registered concrete type") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4747::inner", [] { return std::make_unique<Batch1047ScriptB>(); });
        factory.register_script("Batch4747::middle", [&factory] {
            return factory.create_script("Batch4747::inner");
        });
        factory.register_script("Batch4747::outer", [&factory] {
            return factory.create_script("Batch4747::middle");
        });
        auto created = factory.create_script("Batch4747::outer");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Creator may configure explicit ID, name and visibility together prior to transferring ownership.
    TEST_CASE("batch4747 creator can preconfigure identifier name and visibility together") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4747::full-metadata", [] {
            auto script = std::make_unique<Batch1047ScriptA>();
            script->set_id(Salix::SimpleGuid::from_value(4747007ULL));
            script->set_name("FullMetadata4747");
            script->set_visibility(false);
            return script;
        });
        auto created = factory.create_script("Batch4747::full-metadata");
        REQUIRE(created != nullptr);
        CHECK(created->get_id().get_value() == 4747007ULL);
        CHECK(created->get_name() == "FullMetadata4747");
        CHECK_FALSE(created->is_visible());
    }

    // QA-006 teaching: Trailing space creates a new exact registration key alongside an unspaced sibling.
    TEST_CASE("batch4747 trailing space creates registration key distinct from unspaced sibling") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch4747::space", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch4747::space ", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto plain = factory.create_script("Batch4747::space");
        auto spaced = factory.create_script("Batch4747::space ");
        REQUIRE(plain != nullptr); REQUIRE(spaced != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(plain.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(spaced.get()) != nullptr);
    }
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch5247") {
    // QA-006 teaching: Repeated get() calls must keep returning the same factory address.
    TEST_CASE("batch5247 singleton address remains stable across repeated access") {
        auto& first = Salix::ScriptFactory::get();
        auto& second = Salix::ScriptFactory::get();
        auto& third = Salix::ScriptFactory::get();
        CHECK(&first == &second);
        CHECK(&second == &third);
    }

    // QA-006 teaching: Unknown key lookup returns nullptr without preventing a subsequent valid registration.
    TEST_CASE("batch5247 unique unregistered key returns null without affecting later registrations") {
        auto& factory = Salix::ScriptFactory::get();
        CHECK(factory.create_script("Batch5247::DefinitelyMissing") == nullptr);
        factory.register_script("Batch5247::AfterMissing", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch5247::AfterMissing") != nullptr);
    }

    // QA-006 teaching: Creator registration must not invoke the callback until creation is requested.
    TEST_CASE("batch5247 registration defers creator invocation until request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch5247::Deferred", [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        });
        CHECK(*calls == 0);
        auto created = factory.create_script("Batch5247::Deferred");
        REQUIRE(created != nullptr);
        CHECK(*calls == 1);
    }

    // QA-006 teaching: Each request obtains a separately owned object even when using one mapping repeatedly.
    TEST_CASE("batch5247 repeated creation returns independent owned objects") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5247::Independent", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto first = factory.create_script("Batch5247::Independent");
        auto second = factory.create_script("Batch5247::Independent");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
    }

    // QA-006 teaching: Replacing mapping affects future dynamic types, not objects already handed to consumers.
    TEST_CASE("batch5247 replacing creator affects only future requests") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5247::Replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto existing = factory.create_script("Batch5247::Replace");
        REQUIRE(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
        factory.register_script("Batch5247::Replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto future = factory.create_script("Batch5247::Replace");
        REQUIRE(future != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(future.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
    }

    // QA-006 teaching: Different lettercase keys must not alias one another.
    TEST_CASE("batch5247 registration keys remain case sensitive") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5247::Case", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch5247::case") == nullptr);
        CHECK(factory.create_script("BATCH5247::CASE") == nullptr);
        CHECK(factory.create_script("Batch5247::Case") != nullptr);
    }

    // QA-006 teaching: Leading and trailing whitespace remain distinct exact names in lookup.
    TEST_CASE("batch5247 leading and trailing whitespace form distinct registration keys") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script(" Batch5247::Space", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch5247::Space ", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto leading = factory.create_script(" Batch5247::Space");
        auto trailing = factory.create_script("Batch5247::Space ");
        REQUIRE(leading != nullptr);
        REQUIRE(trailing != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(leading.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(trailing.get()) != nullptr);
    }

    // QA-006 teaching: Null-returning callback is evaluated on each create call, not cached as a missing key.
    TEST_CASE("batch5247 null returning creator is invoked for every request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch5247::Null", [calls]() -> std::unique_ptr<Salix::ScriptElement> {
            ++*calls;
            return nullptr;
        });
        CHECK(factory.create_script("Batch5247::Null") == nullptr);
        CHECK(factory.create_script("Batch5247::Null") == nullptr);
        CHECK(*calls == 2);
    }

    // QA-006 teaching: A thrown callback can be replaced by a successful callback without clearing the entire registry.
    TEST_CASE("batch5247 throwing creator can be replaced by working creator") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5247::ThrowThenRecover", []() -> std::unique_ptr<Salix::ScriptElement> {
            throw std::runtime_error("Batch5247 expected throw");
        });
        CHECK_THROWS_AS(factory.create_script("Batch5247::ThrowThenRecover"), std::runtime_error);
        factory.register_script("Batch5247::ThrowThenRecover", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto recovered = factory.create_script("Batch5247::ThrowThenRecover");
        REQUIRE(recovered != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(recovered.get()) != nullptr);
    }

    // QA-006 teaching: Creator has ownership of instance configuration until it returns the unique_ptr to caller.
    TEST_CASE("batch5247 creator may preconfigure script metadata before ownership transfer") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5247::Configured", [] {
            auto script = std::make_unique<Batch1047ScriptA>();
            script->set_id(Salix::SimpleGuid::from_value(5247007ULL));
            script->set_name("Configured5247");
            script->set_visibility(false);
            return script;
        });
        auto created = factory.create_script("Batch5247::Configured");
        REQUIRE(created != nullptr);
        CHECK(created->get_id().get_value() == 5247007ULL);
        CHECK(created->get_name() == "Configured5247");
        CHECK_FALSE(created->is_visible());
    }
}

TEST_SUITE("Salix::scripting::ScriptFactoryBatch5647") {
    // QA-006 teaching: Factory address must remain stable across repeated singleton access.
    TEST_CASE("batch5647 singleton identity remains stable across repeated access") {
        auto& first = Salix::ScriptFactory::get();
        auto& second = Salix::ScriptFactory::get();
        auto& third = Salix::ScriptFactory::get();
        CHECK(&first == &second);
        CHECK(&second == &third);
    }

    // QA-006 teaching: Missing key must not create a new entry or block later registration.
    TEST_CASE("batch5647 unique missing key returns null without preventing later registration") {
        auto& factory = Salix::ScriptFactory::get();
        CHECK(factory.create_script("Batch5647::Missing") == nullptr);
        factory.register_script("Batch5647::AfterMissing", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch5647::AfterMissing") != nullptr);
    }

    // QA-006 teaching: Registered callback produces its expected derived ScriptElement type.
    TEST_CASE("batch5647 registered creator returns requested concrete type") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5647::Concrete", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto created = factory.create_script("Batch5647::Concrete");
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Repeated creations maintain distinct caller ownership instead of returning one shared instance.
    TEST_CASE("batch5647 repeated creation yields independent owned objects") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5647::Independent", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto first = factory.create_script("Batch5647::Independent");
        auto second = factory.create_script("Batch5647::Independent");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
    }

    // QA-006 teaching: Deferred registration invokes creator once for each explicit lookup.
    TEST_CASE("batch5647 registration defers creator execution until each request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch5647::Deferred", [calls] {
            ++*calls;
            return std::make_unique<Batch1047ScriptA>();
        });
        CHECK(*calls == 0);
        REQUIRE(factory.create_script("Batch5647::Deferred") != nullptr);
        CHECK(*calls == 1);
        REQUIRE(factory.create_script("Batch5647::Deferred") != nullptr);
        CHECK(*calls == 2);
    }

    // QA-006 teaching: Replacement changes only later calls, preserving preexisting instance lifetimes.
    TEST_CASE("batch5647 creator replacement affects only future requests") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5647::Replace", [] { return std::make_unique<Batch1047ScriptA>(); });
        auto existing = factory.create_script("Batch5647::Replace");
        REQUIRE(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
        factory.register_script("Batch5647::Replace", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto future = factory.create_script("Batch5647::Replace");
        REQUIRE(future != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(future.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(existing.get()) != nullptr);
    }

    // QA-006 teaching: Case-sensitive lookup rejects alternate capitalizations while matching exact key.
    TEST_CASE("batch5647 registration keys remain case sensitive") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5647::Case", [] { return std::make_unique<Batch1047ScriptA>(); });
        CHECK(factory.create_script("Batch5647::case") == nullptr);
        CHECK(factory.create_script("BATCH5647::CASE") == nullptr);
        CHECK(factory.create_script("Batch5647::Case") != nullptr);
    }

    // QA-006 teaching: Leading/trailing whitespace survives registration and distinguishes two mappings.
    TEST_CASE("batch5647 leading and trailing whitespace remain distinct keys") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script(" Batch5647::Space", [] { return std::make_unique<Batch1047ScriptA>(); });
        factory.register_script("Batch5647::Space ", [] { return std::make_unique<Batch1047ScriptB>(); });
        auto leading = factory.create_script(" Batch5647::Space");
        auto trailing = factory.create_script("Batch5647::Space ");
        REQUIRE(leading != nullptr);
        REQUIRE(trailing != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptA*>(leading.get()) != nullptr);
        CHECK(dynamic_cast<Batch1047ScriptB*>(trailing.get()) != nullptr);
    }

    // QA-006 teaching: A null-result callback still executes independently for every create request.
    TEST_CASE("batch5647 null returning creator is invoked independently for each request") {
        auto& factory = Salix::ScriptFactory::get();
        auto calls = std::make_shared<int>(0);
        factory.register_script("Batch5647::Null", [calls]() -> std::unique_ptr<Salix::ScriptElement> {
            ++*calls;
            return nullptr;
        });
        CHECK(factory.create_script("Batch5647::Null") == nullptr);
        CHECK(factory.create_script("Batch5647::Null") == nullptr);
        CHECK(*calls == 2);
    }

    // QA-006 teaching: Returned script retains all preconfigured persistent metadata without factory normalization.
    TEST_CASE("batch5647 creator may return fully configured script metadata") {
        auto& factory = Salix::ScriptFactory::get();
        factory.register_script("Batch5647::Configured", [] {
            auto script = std::make_unique<Batch1047ScriptB>();
            script->set_id(Salix::SimpleGuid::from_value(5647007ULL));
            script->set_name("Configured5647");
            script->set_visibility(false);
            return script;
        });
        auto created = factory.create_script("Batch5647::Configured");
        REQUIRE(created != nullptr);
        CHECK(created->get_id().get_value() == 5647007ULL);
        CHECK(created->get_name() == "Configured5647");
        CHECK_FALSE(created->is_visible());
    }
}

