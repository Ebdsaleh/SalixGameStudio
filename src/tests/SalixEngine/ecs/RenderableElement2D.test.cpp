// QA-006: RenderableElement2D is an abstract intermediate ECS type with shared visibility storage from Element; concrete MockRenderableElement2D only records virtual dispatch.
// The mock borrows IRenderer*, InitContext& and Entity*; no sprite asset, scene draw or native 2D renderer is constructed here.
#include <doctest.h>
#include <Salix/ecs/RenderableElement2D.h>
#include <Salix/ecs/Entity.h>
#include <Salix/core/InitContext.h>
#include <Tests/SalixEngine/mocking/ecs/MockRenderableElement.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <memory>
#include <string>

TEST_SUITE("Salix::ecs::RenderableElement2DBatch1547") {
    // QA-006 teaching: 2D renderables begin visible when read through the intermediate RenderableElement2D type.
    TEST_CASE("2D renderable defaults visible through its own base layer") {
        MockRenderableElement2D element;
        Salix::RenderableElement2D* base = &element;
        CHECK(base->is_visible());
    }

    // QA-006 teaching: The intermediate and generic RenderableElement bases must observe one shared visibility flag.
    TEST_CASE("2D renderable visibility writes remain observable through RenderableElement base") {
        MockRenderableElement2D element;
        Salix::RenderableElement* parent = &element;
        element.set_visibility(false);
        CHECK_FALSE(parent->is_visible());
        parent->set_visibility(true);
        CHECK(element.is_visible());
    }

    // QA-006 teaching: Rendering through 2D abstract interface reaches the concrete mock with the exact borrowed renderer.
    TEST_CASE("2D renderable render dispatch receives exact renderer pointer") {
        MockRenderableElement2D element;
        MockIRenderer renderer;
        Salix::RenderableElement2D* base = &element;
        base->render(&renderer);
        CHECK(element.render_calls == 1);
        CHECK(element.last_renderer == &renderer);
    }

    // QA-006 teaching: on_load through the 2D base receives exactly the supplied InitContext reference.
    TEST_CASE("2D renderable on load receives exact initialization context") {
        MockRenderableElement2D element;
        Salix::InitContext context{};
        Salix::RenderableElement2D* base = &element;
        base->on_load(context);
        CHECK(element.load_calls == 1);
        CHECK(element.last_context == &context);
    }

    // QA-006 teaching: 2D mock's class identity remains different from the generic renderable probe despite shared base behavior.
    TEST_CASE("2D renderable identity remains distinct from generic renderable mock") {
        MockRenderableElement2D two_d;
        MockRenderableElementContract generic;
        CHECK(std::string(two_d.get_class_name()) == "MockRenderableElement2D");
        CHECK(std::string(generic.get_class_name()) == "MockRenderableElementContract");
    }

    // QA-006 teaching: Display name changes are UI metadata and cannot change class/type identity.
    TEST_CASE("2D renderable inherited name mutation does not alter class identity") {
        MockRenderableElement2D element;
        element.set_name("Sprite Layer");
        CHECK(element.get_name() == "Sprite Layer");
        CHECK(std::string(element.get_class_name()) == "MockRenderableElement2D");
    }

    // QA-006 teaching: The inherited owner is a borrowed Entity*; setting it cannot consume or destroy the Entity.
    TEST_CASE("2D renderable owner pointer is inherited and nonowning") {
        MockRenderableElement2D element;
        Salix::Entity owner;
        element.set_owner(&owner);
        CHECK(element.get_owner() == &owner);
        CHECK(owner.get_transform() != nullptr);
    }

    // QA-006 teaching: Render and load must leave existing hidden state untouched while separately updating their counters.
    TEST_CASE("2D renderable visibility stays unchanged by render and load calls") {
        MockRenderableElement2D element;
        Salix::InitContext context{};
        element.set_visibility(false);
        element.render(nullptr);
        element.on_load(context);
        CHECK_FALSE(element.is_visible());
        CHECK(element.render_calls == 1);
        CHECK(element.load_calls == 1);
    }

    // QA-006 teaching: Two 2D mock instances retain independent names, visibility and lifecycle observations.
    TEST_CASE("separate 2D renderables keep independent names visibility and counters") {
        MockRenderableElement2D first;
        MockRenderableElement2D second;
        first.set_name("First");
        first.set_visibility(false);
        first.render(nullptr);
        CHECK(first.get_name() == "First");
        CHECK_FALSE(first.is_visible());
        CHECK(second.get_name() == "Element");
        CHECK(second.is_visible());
        CHECK(second.render_calls == 0);
    }

    // QA-006 teaching: Deleting a 2D mock through its RenderableElement base exercises virtual destructor behavior.
    TEST_CASE("2D renderable supports polymorphic destruction through RenderableElement base") {
        std::unique_ptr<Salix::RenderableElement> element =
            std::make_unique<MockRenderableElement2D>();
        REQUIRE(element != nullptr);
        CHECK(std::string(element->get_class_name()) == "MockRenderableElement2D");
        CHECK(element->is_visible());
    }
}

TEST_SUITE("Salix::ecs::RenderableElement2DBatch6747") {
    // QA-006 teaching: Repeated render dispatch must store the latest renderer and total invocation count.
    TEST_CASE("batch6747 repeated render calls keep latest renderer") {
        MockRenderableElement2D element;
        MockIRenderer first;
        MockIRenderer second;
        element.render(&first);
        element.render(&second);
        CHECK(element.render_calls == 2);
        CHECK(element.last_renderer == &second);
    }

    // QA-006 teaching: A null renderer argument replaces a previously observed address in the fake without GPU access.
    TEST_CASE("batch6747 renderer pointer can be cleared with null render") {
        MockRenderableElement2D element;
        MockIRenderer renderer;
        element.render(&renderer);
        element.render(nullptr);
        CHECK(element.render_calls == 2);
        CHECK(element.last_renderer == nullptr);
    }

    // QA-006 teaching: Multiple loads retain the latest borrowed InitContext and exact count.
    TEST_CASE("batch6747 repeated load calls keep latest context pointer") {
        MockRenderableElement2D element;
        Salix::InitContext first{};
        Salix::InitContext second{};
        element.on_load(first);
        element.on_load(second);
        CHECK(element.load_calls == 2);
        CHECK(element.last_context == &second);
    }

    // QA-006 teaching: Hidden visibility persists across consecutive render calls until explicitly changed.
    TEST_CASE("batch6747 visibility survives repeated render calls") {
        MockRenderableElement2D element;
        element.set_visibility(false);
        element.render(nullptr);
        element.render(nullptr);
        CHECK_FALSE(element.is_visible());
    }

    // QA-006 teaching: Display name persists across multiple on_load calls rather than resetting to Element default.
    TEST_CASE("batch6747 inherited name survives repeated load calls") {
        MockRenderableElement2D element;
        Salix::InitContext context{};
        element.set_name("TwoD6747");
        element.on_load(context);
        element.on_load(context);
        CHECK(element.get_name() == "TwoD6747");
    }

    // QA-006 teaching: Changing owner must not manipulate render/load accounting; the fake does not own Entity.
    TEST_CASE("batch6747 owner can be replaced independently of lifecycle counters") {
        Salix::Entity first;
        Salix::Entity second;
        MockRenderableElement2D element;
        element.set_owner(&first);
        element.set_owner(&second);
        CHECK(element.get_owner() == &second);
        CHECK(element.render_calls == 0);
        CHECK(element.load_calls == 0);
    }

    // QA-006 teaching: An explicitly invalid GUID stays invalid across lifecycle hooks instead of being auto-generated.
    TEST_CASE("batch6747 invalid identifier remains invalid after lifecycle calls") {
        MockRenderableElement2D element;
        Salix::InitContext context{};
        element.set_id(Salix::SimpleGuid::invalid());
        element.render(nullptr);
        element.on_load(context);
        CHECK_FALSE(element.get_id().is_valid());
    }

    // QA-006 teaching: The concrete 2D class name remains constant when authored display name is replaced.
    TEST_CASE("batch6747 class identity remains stable after display name replacement") {
        MockRenderableElement2D element;
        element.set_name("");
        CHECK(std::string(element.get_class_name()) == "MockRenderableElement2D");
        element.set_name("Changed6747");
        CHECK(std::string(element.get_class_name()) == "MockRenderableElement2D");
    }

    // QA-006 teaching: Generic RenderableElement pointer and 2D pointer must read/write the same inherited visibility field.
    TEST_CASE("batch6747 generic renderable base observes same visibility storage") {
        MockRenderableElement2D element;
        Salix::RenderableElement& parent = element;
        parent.set_visibility(false);
        CHECK_FALSE(element.is_visible());
        element.set_visibility(true);
        CHECK(parent.is_visible());
    }

    // QA-006 teaching: Two instances retain separate authored state even if only the first is rendered.
    TEST_CASE("batch6747 separate 2D renderables keep state independent") {
        MockRenderableElement2D first;
        MockRenderableElement2D second;
        first.set_name("First6747");
        first.set_visibility(false);
        first.render(nullptr);
        CHECK(second.get_name() == "Element");
        CHECK(second.is_visible());
        CHECK(second.render_calls == 0);
    }
}
