#include <doctest.h>
#include <Salix/core/IPlugin.h>
#include <Salix/core/InitContext.h>
#include <Tests/SalixEngine/mocking/core/MockIPlugin.h>
#include <memory>
#include <string>

namespace {
// Fixture: a derived plugin whose destructor reports through a borrowed flag.
// The owning base pointer must destroy the concrete object exactly once.
class Batch1247DestructionPlugin : public MockIPlugin {
public:
    explicit Batch1247DestructionPlugin(bool* destroyed) : destroyed_(destroyed) {}
    ~Batch1247DestructionPlugin() override {
        if (destroyed_) {
            *destroyed_ = true;
        }
    }

private:
    bool* destroyed_;
};
}

// Test contract: IPlugin exposes explicit register/startup/shutdown hooks. Mock call logs distinguish protocol ordering from implicit work, while InitContext references are borrowed and may be intentionally mutated by plugins.
TEST_SUITE("Salix::core::IPluginBatch1247") {
    // Why: Constructing a plugin must not register types, start services or shut down implicitly; hosts control every lifecycle transition.
    TEST_CASE("plugin construction performs no lifecycle callbacks implicitly") {
        MockIPlugin plugin;
        CHECK(plugin.register_calls == 0);
        CHECK(plugin.startup_calls == 0);
        CHECK(plugin.shutdown_calls == 0);
        CHECK(plugin.call_order.empty());
    }

    // Why: Calling on_register_types through IPlugin* reaches the concrete override exactly once and records the first event.
    TEST_CASE("plugin interface dispatches register types callback") {
        MockIPlugin plugin;
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_register_types();
        CHECK(plugin.register_calls == 1);
        REQUIRE(plugin.call_order.size() == 1);
        CHECK(plugin.call_order[0] == "register");
    }

    // Why: Startup receives the original mutable InitContext by address, allowing plugins to configure shared startup state.
    TEST_CASE("plugin interface startup receives the exact mutable InitContext reference") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_startup(context);
        CHECK(plugin.startup_calls == 1);
        CHECK(plugin.last_context == &context);
    }

    // Why: Shutdown is a separately dispatched hook and can be observed even without a prior startup in the mock.
    TEST_CASE("plugin interface dispatches shutdown callback without requiring startup") {
        MockIPlugin plugin;
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_shutdown();
        CHECK(plugin.shutdown_calls == 1);
        REQUIRE(plugin.call_order.size() == 1);
        CHECK(plugin.call_order[0] == "shutdown");
    }

    // Why: Register, startup and shutdown form an explicit ordered sequence; no hook may be silently swapped by the interface.
    TEST_CASE("plugin lifecycle preserves explicit register startup shutdown ordering") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_register_types();
        interface_ptr->on_startup(context);
        interface_ptr->on_shutdown();
        REQUIRE(plugin.call_order.size() == 3);
        CHECK(plugin.call_order[0] == "register");
        CHECK(plugin.call_order[1] == "startup");
        CHECK(plugin.call_order[2] == "shutdown");
    }

    // Why: Repeated registration requests are each observable; the interface does not deduplicate host calls.
    TEST_CASE("plugin interface allows repeated type registration requests to remain observable") {
        MockIPlugin plugin;
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_register_types();
        interface_ptr->on_register_types();
        CHECK(plugin.register_calls == 2);
        CHECK(plugin.startup_calls == 0);
    }

    // Why: Successive startups store the latest supplied InitContext address, not a stale pointer from the first activation.
    TEST_CASE("plugin repeated startup updates the most recently supplied context reference") {
        MockIPlugin plugin;
        Salix::InitContext first{};
        Salix::InitContext second{};
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_startup(first);
        CHECK(plugin.last_context == &first);
        interface_ptr->on_startup(second);
        CHECK(plugin.last_context == &second);
        CHECK(plugin.startup_calls == 2);
    }

    // Why: The startup hook may deliberately write engine mode and DLL path into the borrowed context; those writes remain visible to the host.
    TEST_CASE("plugin startup callback can intentionally configure shared initialization context") {
        MockIPlugin plugin;
        plugin.startup_handler = [](Salix::InitContext& context) {
            context.engine_mode = Salix::EngineMode::Game;
            context.project_dll_path = "PluginGame.dll";
        };

        Salix::InitContext context{};
        Salix::IPlugin* interface_ptr = &plugin;
        interface_ptr->on_startup(context);

        CHECK(context.engine_mode == Salix::EngineMode::Game);
        CHECK(context.project_dll_path == "PluginGame.dll");
    }

    // Why: Two plugin objects keep separate call histories and context pointers, ruling out static shared lifecycle state.
    TEST_CASE("separate plugin instances maintain independent lifecycle accounting") {
        MockIPlugin first;
        MockIPlugin second;
        Salix::InitContext context{};
        first.on_register_types();
        first.on_startup(context);
        second.on_shutdown();
        CHECK(first.register_calls == 1);
        CHECK(first.startup_calls == 1);
        CHECK(first.shutdown_calls == 0);
        CHECK(second.register_calls == 0);
        CHECK(second.startup_calls == 0);
        CHECK(second.shutdown_calls == 1);
    }

    // Why: Deleting through IPlugin* invokes the derived destructor; the destruction flag catches a missing virtual destructor.
    TEST_CASE("plugin interface virtual destructor destroys concrete implementation through base ownership") {
        bool destroyed = false;
        {
            std::unique_ptr<Salix::IPlugin> plugin =
                std::make_unique<Batch1247DestructionPlugin>(&destroyed);
            CHECK_FALSE(destroyed);
        }
        CHECK(destroyed);
    }
}

TEST_SUITE("Salix::core::IPluginBatch6447") {
    // Why: Repeated registration logs two registration events and no hidden startup or shutdown.
    TEST_CASE("batch6447 repeated registration preserves exact call order") {
        MockIPlugin plugin;
        Salix::IPlugin& interface = plugin;
        interface.on_register_types();
        interface.on_register_types();
        REQUIRE(plugin.call_order.size() == 2);
        CHECK(plugin.call_order[0] == "register");
        CHECK(plugin.call_order[1] == "register");
    }

    // Why: A host can invoke startup without registering first; the mock records only the explicitly requested hook.
    TEST_CASE("batch6447 startup without registration records only startup") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        Salix::IPlugin& interface = plugin;
        interface.on_startup(context);
        REQUIRE(plugin.call_order.size() == 1);
        CHECK(plugin.call_order[0] == "startup");
        CHECK(plugin.register_calls == 0);
    }

    // Why: Repeated shutdown invocations remain visible and must not be silently collapsed by base-class logic.
    TEST_CASE("batch6447 shutdown may be called repeatedly and remains observable") {
        MockIPlugin plugin;
        Salix::IPlugin& interface = plugin;
        interface.on_shutdown();
        interface.on_shutdown();
        CHECK(plugin.shutdown_calls == 2);
        REQUIRE(plugin.call_order.size() == 2);
        CHECK(plugin.call_order[0] == "shutdown");
        CHECK(plugin.call_order[1] == "shutdown");
    }

    // Why: A startup override may change DPI while preserving engine mode, demonstrating independent context fields.
    TEST_CASE("batch6447 startup handler can mutate DPI without touching engine mode") {
        MockIPlugin plugin;
        plugin.startup_handler = [](Salix::InitContext& context) {
            context.dpi_scale = 6.447f;
        };
        Salix::InitContext context{};
        context.engine_mode = Salix::EngineMode::Editor;
        plugin.on_startup(context);
        CHECK(context.dpi_scale == doctest::Approx(6.447f));
        CHECK(context.engine_mode == Salix::EngineMode::Editor);
    }

    // Why: A startup override can write a DLL path without changing renderer selection.
    TEST_CASE("batch6447 startup handler can mutate project path without touching renderer type") {
        MockIPlugin plugin;
        plugin.startup_handler = [](Salix::InitContext& context) {
            context.project_dll_path = "Batch6447.dll";
        };
        Salix::InitContext context{};
        context.renderer_type = Salix::RendererType::OpenGL;
        plugin.on_startup(context);
        CHECK(context.project_dll_path == "Batch6447.dll");
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
    }

    // Why: Supplying the same context twice retains the exact borrowed address through both startup callbacks.
    TEST_CASE("batch6447 startup receives same context across repeated calls") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        plugin.on_startup(context);
        REQUIRE(plugin.last_context == &context);
        plugin.on_startup(context);
        CHECK(plugin.last_context == &context);
        CHECK(plugin.startup_calls == 2);
    }

    // Why: Register-startup-register order remains as requested rather than being rearranged into a fixed template.
    TEST_CASE("batch6447 register startup register ordering remains exact") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        plugin.on_register_types();
        plugin.on_startup(context);
        plugin.on_register_types();
        REQUIRE(plugin.call_order.size() == 3);
        CHECK(plugin.call_order[0] == "register");
        CHECK(plugin.call_order[1] == "startup");
        CHECK(plugin.call_order[2] == "register");
    }

    // Why: Shutdown then startup is observable as given; the interface itself does not enforce application policy.
    TEST_CASE("batch6447 shutdown startup ordering remains observable") {
        MockIPlugin plugin;
        Salix::InitContext context{};
        plugin.on_shutdown();
        plugin.on_startup(context);
        REQUIRE(plugin.call_order.size() == 2);
        CHECK(plugin.call_order[0] == "shutdown");
        CHECK(plugin.call_order[1] == "startup");
    }

    // Why: Different plugin instances hold their own last-context pointers even when invoked through a shared base type.
    TEST_CASE("batch6447 independent plugins never share last context pointer") {
        MockIPlugin first;
        MockIPlugin second;
        Salix::InitContext a{};
        Salix::InitContext b{};
        first.on_startup(a);
        second.on_startup(b);
        CHECK(first.last_context == &a);
        CHECK(second.last_context == &b);
        CHECK(first.last_context != second.last_context);
    }

    // Why: Owning a plugin polymorphically permits the full explicit lifecycle and safely destroys the concrete implementation.
    TEST_CASE("batch6447 polymorphic ownership dispatches complete lifecycle") {
        std::unique_ptr<Salix::IPlugin> plugin = std::make_unique<MockIPlugin>();
        Salix::InitContext context{};
        CHECK_NOTHROW(plugin->on_register_types());
        CHECK_NOTHROW(plugin->on_startup(context));
        CHECK_NOTHROW(plugin->on_shutdown());
    }
}
