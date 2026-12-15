// QA-006: CameraPassFixture owns a RealmManager, real Camera and RenderableElement2D probe with a MockSpatialRenderer. The renderer's original MockICamera pointer is borrowed and must be restored after the pass.
// The probe records whichever camera is active *during* rendering, even if a render callback throws. This is an integration contract across RealmManager/Realm/Camera and IRenderer3D, not native pixel verification.
#include <doctest.h>
#include <Salix/management/RealmManager.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/RenderableElement2D.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <stdexcept>

namespace {
    class CameraPassProbe final : public Salix::RenderableElement2D {
    public:
        int renders = 0;
        int updates = 0;
        Salix::ICamera* observed_camera = nullptr;
        Salix::IRenderer* observed_renderer = nullptr;
        bool throw_on_render = false;

        const char* get_class_name() const override { return "CRI073cCameraPassProbe"; }
        void on_load(const Salix::InitContext&) override {}
        void update(float) override { ++updates; }
        void render(Salix::IRenderer* renderer) override {
            ++renders;
            observed_renderer = renderer;
            auto* spatial = dynamic_cast<Salix::IRenderer3D*>(renderer);
            observed_camera = spatial ? spatial->get_active_camera() : nullptr;
            if (throw_on_render) throw std::runtime_error("CRI073c render failure");
        }
    };

    struct CameraPassFixture {
        MockICamera original;
        MockSpatialRenderer renderer;
        Salix::RealmManager manager;
        Salix::Realm* realm = nullptr;
        Salix::Entity* camera_entity = nullptr;
        Salix::Camera* camera = nullptr;
        CameraPassProbe* probe = nullptr;

        CameraPassFixture() {
            renderer.set_active_camera(&original);
            realm = manager.create_realm("CameraPass", "Assets/Realms/CameraPass.json");
            REQUIRE(realm);
            REQUIRE(manager.set_active_realm("CameraPass"));
            camera_entity = realm->create_entity("MainCamera");
            REQUIRE(camera_entity);
            camera = camera_entity->add_element<Salix::Camera>();
            REQUIRE(camera);
            auto* drawable = realm->create_entity("Drawable");
            REQUIRE(drawable);
            probe = drawable->add_element<CameraPassProbe>();
            REQUIRE(probe);
        }
    };
}

TEST_SUITE("CRI073c") {
    // QA-006 teaching: Selected live camera GUID is authoritative for the temporary runtime render pass even with inactive Camera state; after drawing restore caller's previous borrowed camera pointer.
    TEST_CASE("runtime render pass borrows selected live camera and restores previous camera") {
        CameraPassFixture f;
        // The stored selection is authoritative; no cached pointer or
        // active flag is required merely to resolve this render pass.
        f.realm->set_main_camera_entity(f.camera_entity->get_id());
        CHECK(f.realm->get_active_camera() == nullptr);
        CHECK_FALSE(f.camera->get_is_active());
        f.manager.render(&f.renderer);
        CHECK(f.probe->renders == 1);
        CHECK(f.probe->observed_camera == f.camera);
        CHECK(f.probe->observed_renderer == &f.renderer);
        CHECK(f.renderer.get_active_camera() == &f.original);
        CHECK(f.realm->get_active_camera() == nullptr);
        CHECK_FALSE(f.camera->get_is_active());
    }

    // QA-006 teaching: Entity visibility does not invalidate an explicitly selected Camera, and the pass must still restore previous renderer camera.
    TEST_CASE("camera entity visibility does not disable its selected view") {
        CameraPassFixture f;
        f.realm->set_active_camera_entity(f.camera_entity->get_id());
        f.camera_entity->set_visible(false);
        f.manager.render(&f.renderer);
        CHECK(f.probe->renders == 1);
        CHECK(f.probe->observed_camera == f.camera);
        CHECK(f.renderer.get_active_camera() == &f.original);
        CHECK(f.camera->get_is_active());
    }

    // QA-006 teaching: Missing, noncamera and purged explicit selections prevent spatial render dispatch rather than borrowing an unrelated Camera; gameplay update can still continue.
    TEST_CASE("explicit missing noncamera and purged selections do not borrow an unrelated camera") {
        CameraPassFixture f;
        SUBCASE("missing entity") {
            f.realm->set_main_camera_entity(Salix::SimpleGuid::from_value(73030001ULL));
            REQUIRE(f.realm->get_entity_by_id(f.realm->get_main_camera_entity_id()) == nullptr);
        }
        SUBCASE("entity without a camera") {
            auto* other = f.realm->create_entity("NotCamera");
            REQUIRE(other);
            f.realm->set_main_camera_entity(other->get_id());
        }
        SUBCASE("purged camera entity before maintenance") {
            f.realm->set_main_camera_entity(f.camera_entity->get_id());
            f.camera_entity->simple_purge();
        }
        f.manager.render(&f.renderer);
        CHECK(f.probe->renders == 0);
        CHECK(f.renderer.get_active_camera() == &f.original);
        f.manager.update(0.1f);
        CHECK(f.probe->updates == 1);
    }

    // QA-006 teaching: No selected Camera keeps caller's existing spatial active camera, while a common nonspatial renderer passes through with no spatial camera.
    TEST_CASE("camera-free and nonspatial paths keep existing dispatch behavior") {
        CameraPassFixture f;
        f.manager.render(&f.renderer);
        CHECK(f.probe->renders == 1);
        CHECK(f.probe->observed_camera == &f.original);
        CHECK(f.renderer.get_active_camera() == &f.original);
        f.realm->set_main_camera_entity(f.camera_entity->get_id());
        MockIRenderer common;
        f.manager.render(&common);
        CHECK(f.probe->renders == 2);
        CHECK(f.probe->observed_renderer == &common);
        CHECK(f.probe->observed_camera == nullptr);
        CHECK(f.renderer.get_active_camera() == &f.original);
    }

    // QA-006 teaching: If the RenderableElement throws, restore the prior camera through cleanup and allow a later pass even when caller's camera is null.
    TEST_CASE("selected pass restores caller camera when rendering throws") {
        CameraPassFixture f;
        f.realm->set_main_camera_entity(f.camera_entity->get_id());
        f.probe->throw_on_render = true;
        CHECK_THROWS_AS(f.manager.render(&f.renderer), std::runtime_error);
        CHECK(f.probe->observed_camera == f.camera);
        CHECK(f.renderer.get_active_camera() == &f.original);
        f.probe->throw_on_render = false;
        f.renderer.set_active_camera(nullptr);
        f.manager.render(&f.renderer);
        CHECK(f.probe->renders == 2);
        CHECK(f.probe->observed_camera == f.camera);
        CHECK(f.renderer.get_active_camera() == nullptr);
    }

    // QA-006 teaching: Switching Realm and then shutting manager down cannot leave renderer borrowing a now-destroyed Realm Camera; the external caller camera remains intact.
    TEST_CASE("switching or destroying realms does not retain their borrowed cameras") {
        CameraPassFixture f;
        f.realm->set_main_camera_entity(f.camera_entity->get_id());
        f.manager.render(&f.renderer);
        CHECK(f.probe->observed_camera == f.camera);
        CHECK(f.renderer.get_active_camera() == &f.original);

        auto* other = f.manager.create_realm("Other", "Assets/Realms/Other.json");
        REQUIRE(other);
        auto* entity = other->create_entity("OtherCamera");
        REQUIRE(entity);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera);
        other->set_main_camera_entity(entity->get_id());
        auto* drawable = other->create_entity("OtherDrawable");
        REQUIRE(drawable);
        auto* probe = drawable->add_element<CameraPassProbe>();
        REQUIRE(probe);
        REQUIRE(f.manager.set_active_realm("Other"));
        f.manager.render(&f.renderer);
        CHECK(probe->renders == 1);
        CHECK(probe->observed_camera == camera);
        CHECK(f.renderer.get_active_camera() == &f.original);

        f.manager.shutdown();
        CHECK(f.manager.get_active_realm() == nullptr);
        f.manager.render(&f.renderer);
        CHECK(f.renderer.get_active_camera() == &f.original);
    }
}
