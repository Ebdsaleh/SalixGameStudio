// QA-006: VisibilityProbe068 is a real Entity/Realm-owned RenderableElement counting update and render calls, not a GPU probe.
// The tests intentionally distinguish per-element visibility and Entity master visibility from gameplay update eligibility and permanent purge.
// CRI068: runtime rendering eligibility independent of gameplay updates.
#include <doctest.h>
#include <Salix/ecs/RenderableElement.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Realm.h>
#include <Salix/core/InitContext.h>

namespace {
    class VisibilityProbe068 final : public Salix::RenderableElement {
    public:
        const char* get_class_name() const override { return "VisibilityProbe068"; }
        void on_load(const Salix::InitContext&) override {}
        void update(float dt) override { ++updates; last_delta = dt; }
        void render(Salix::IRenderer*) override { ++renders; }
        int updates = 0;
        int renders = 0;
        float last_delta = 0.0f;
    };
}

TEST_SUITE("CRI068") {
    // QA-006 teaching: Entity.render filters individual hidden renderable components, while Entity.update still calls both regardless of render visibility.
    TEST_CASE("runtime Entity rendering respects each renderable visibility flag") {
        Salix::Entity entity;
        auto* first = entity.add_element<VisibilityProbe068>();
        auto* second = entity.add_element<VisibilityProbe068>();
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        REQUIRE(first != second);
        second->set_visibility(false);
        entity.render(nullptr);
        CHECK(first->renders == 1);
        CHECK(second->renders == 0);
        first->set_visibility(false);
        second->set_visibility(true);
        entity.render(nullptr);
        CHECK(first->renders == 1);
        CHECK(second->renders == 1);
        entity.update(0.25f);
        CHECK(first->updates == 1);
        CHECK(second->updates == 1);
        CHECK(first->last_delta == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Entity-level hidden state suppresses all rendering without rewriting element-level visibility flags, and normal updates continue.
    TEST_CASE("direct Entity render respects master visibility without changing element flags") {
        Salix::Entity entity;
        auto* first = entity.add_element<VisibilityProbe068>();
        auto* second = entity.add_element<VisibilityProbe068>();
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        second->set_visibility(false);
        entity.set_visible(false);
        entity.render(nullptr);
        CHECK(first->renders == 0);
        CHECK(second->renders == 0);
        CHECK(first->is_visible());
        CHECK_FALSE(second->is_visible());
        entity.update(0.5f);
        CHECK(first->updates == 1);
        CHECK(second->updates == 1);
        entity.set_visible(true);
        entity.render(nullptr);
        CHECK(first->renders == 1);
        CHECK(second->renders == 0);
    }

    // QA-006 teaching: Realm traversal renders visible entities, keeps hidden entities updating, and excludes purged entities from both update and render even on direct call.
    TEST_CASE("Realm traversal separates visibility from updates and purge") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Ghost");
        auto* other = realm.create_entity("Other");
        REQUIRE(entity != nullptr);
        REQUIRE(other != nullptr);
        auto* ghost = entity->add_element<VisibilityProbe068>();
        auto* shadow = entity->add_element<VisibilityProbe068>();
        auto* independent = other->add_element<VisibilityProbe068>();
        REQUIRE(ghost != nullptr);
        REQUIRE(shadow != nullptr);
        REQUIRE(independent != nullptr);
        shadow->set_visibility(false);
        realm.render(nullptr);
        CHECK(ghost->renders == 1);
        CHECK(shadow->renders == 0);
        CHECK(independent->renders == 1);
        entity->set_visible(false);
        realm.update(0.125f);
        realm.render(nullptr);
        CHECK(ghost->updates == 1);
        CHECK(shadow->updates == 1);
        CHECK(independent->updates == 1);
        CHECK(ghost->renders == 1);
        CHECK(shadow->renders == 0);
        CHECK(independent->renders == 2);
        entity->set_visible(true);
        realm.render(nullptr);
        CHECK(ghost->renders == 2);
        CHECK(shadow->renders == 0);
        CHECK(independent->renders == 3);
        entity->simple_purge();
        realm.update(0.25f);
        realm.render(nullptr);
        entity->render(nullptr);
        CHECK(ghost->updates == 1);
        CHECK(shadow->updates == 1);
        CHECK(ghost->renders == 2);
        CHECK(shadow->renders == 0);
        CHECK(independent->updates == 2);
        CHECK(independent->renders == 4);
    }
}
