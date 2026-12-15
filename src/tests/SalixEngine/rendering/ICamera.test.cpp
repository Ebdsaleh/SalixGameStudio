// QA-006 educational scope: ICamera promises matrix references and virtual projection hooks; its transform/activation/2D defaults are intentionally neutral.
// The stateful MockICamera owns its Transform; the minimal camera tests distinguish inherited no-ops from mock overrides.
// Neither fixture creates a native graphics context or proves projected pixels.
#include <doctest.h>
#include <Salix/rendering/ICamera.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <glm/glm.hpp>
#include <memory>

namespace {
class Batch1347MinimalCamera : public Salix::ICamera {
public:
    const glm::mat4& get_view_matrix() override { return view; }
    const glm::mat4& get_projection_matrix() override { return projection; }
    const Salix::ProjectionMode& get_projection_mode() const override { return mode; }
    void set_projection_mode(Salix::ProjectionMode new_mode) override { mode = new_mode; }
    void set_orthographic_size(float size) override { orthographic_size = size; }

    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    Salix::ProjectionMode mode = Salix::ProjectionMode::Perspective;
    float orthographic_size = 10.0f;
};
}

TEST_SUITE("Salix::rendering::ICameraBatch1347") {
    // QA-006 teaching: Without an override, get_transform returns nullptr: not every camera is bound to an ECS Transform.
    TEST_CASE("camera interface default transform accessor returns null") {
        Batch1347MinimalCamera camera;
        Salix::ICamera* interface_ptr = &camera;
        CHECK(interface_ptr->get_transform() == nullptr);
    }

    // QA-006 teaching: A minimal camera's inherited active getter is false, so callers must not infer participation from construction.
    TEST_CASE("camera interface default active state is false") {
        Batch1347MinimalCamera camera;
        Salix::ICamera* interface_ptr = &camera;
        CHECK_FALSE(interface_ptr->get_is_active());
    }

    // QA-006 teaching: Base activate/deactivate/set_is_active are safe no-ops; a concrete camera must opt into lifecycle state.
    TEST_CASE("camera interface default activation hooks are safe no-ops") {
        Batch1347MinimalCamera camera;
        Salix::ICamera* interface_ptr = &camera;
        interface_ptr->set_is_active(true);
        interface_ptr->activate();
        CHECK_FALSE(interface_ptr->get_is_active());
        interface_ptr->deactivate();
        CHECK_FALSE(interface_ptr->get_is_active());
    }

    // QA-006 teaching: Projection mode is a virtual contract and a stateful fake can switch its own mode through ICamera.
    TEST_CASE("camera interface projection mode dispatches through stateful mock") {
        MockICamera camera;
        Salix::ICamera* interface_ptr = &camera;
        CHECK(interface_ptr->get_projection_mode() == Salix::ProjectionMode::Perspective);
        interface_ptr->set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(interface_ptr->get_projection_mode() == Salix::ProjectionMode::Orthographic);
    }

    // QA-006 teaching: Orthographic size setter reaches the configured fake without rebuilding a real projection matrix.
    TEST_CASE("camera interface orthographic size reaches concrete implementation") {
        MockICamera camera;
        Salix::ICamera* interface_ptr = &camera;
        interface_ptr->set_orthographic_size(42.5f);
        CHECK(camera.get_mock_orthographic_size() == doctest::Approx(42.5f));
    }

    // QA-006 teaching: Two-dimensional mode is optional; the mock override records the request without changing projection.
    TEST_CASE("camera interface two dimensional mode reaches concrete implementation") {
        MockICamera camera;
        Salix::ICamera* interface_ptr = &camera;
        interface_ptr->set_2D_mode(true);
        CHECK(camera.get_mock_2d_mode());
        interface_ptr->set_2D_mode(false);
        CHECK_FALSE(camera.get_mock_2d_mode());
    }

    // QA-006 teaching: get_transform exposes the mock-owned Transform as a borrowed pointer; it must not outlive the camera.
    TEST_CASE("camera interface mock exposes owned transform without transferring ownership") {
        MockICamera camera;
        Salix::ICamera* interface_ptr = &camera;
        REQUIRE(interface_ptr->get_transform() != nullptr);
        CHECK(interface_ptr->get_transform() == camera.get_transform());
    }

    // QA-006 teaching: View/projection getters return references to the mock's configured matrices rather than temporary values.
    TEST_CASE("camera interface returns configured view and projection matrices") {
        MockICamera camera;
        camera.set_mock_view_matrix(glm::mat4(2.0f));
        camera.set_mock_projection_matrix(glm::mat4(3.0f));
        Salix::ICamera* interface_ptr = &camera;
        CHECK(interface_ptr->get_view_matrix()[0][0] == doctest::Approx(2.0f));
        CHECK(interface_ptr->get_projection_matrix()[0][0] == doctest::Approx(3.0f));
    }

    // QA-006 teaching: Activate and deactivate on the mock update the same active flag used by set_is_active.
    TEST_CASE("camera interface active state supports set activate and deactivate") {
        MockICamera camera;
        Salix::ICamera* interface_ptr = &camera;
        interface_ptr->set_is_active(true);
        CHECK(interface_ptr->get_is_active());
        interface_ptr->deactivate();
        CHECK_FALSE(interface_ptr->get_is_active());
        interface_ptr->activate();
        CHECK(interface_ptr->get_is_active());
    }

    // QA-006 teaching: Deleting through ICamera must invoke the concrete destructor, releasing any mock-owned Transform.
    TEST_CASE("camera interface supports polymorphic destruction") {
        std::unique_ptr<Salix::ICamera> camera = std::make_unique<MockICamera>();
        REQUIRE(camera != nullptr);
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera->get_projection_mode() == Salix::ProjectionMode::Orthographic);
    }
}

TEST_SUITE("Salix::rendering::ICameraBatch6347") {
    // QA-006 teaching: The minimal implementation begins in Perspective regardless of inherited activity defaults.
    TEST_CASE("batch6347 minimal camera begins in perspective projection") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Calling set_projection_mode via the abstract base reaches the minimal implementation's own mode storage.
    TEST_CASE("batch6347 minimal camera projection setter dispatches through interface") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.mode == Salix::ProjectionMode::Orthographic);
    }

    // QA-006 teaching: A minimal camera's setter stores orthographic size as a scalar; that does not imply calculated projection.
    TEST_CASE("batch6347 minimal camera orthographic size setter stores exact value") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.set_orthographic_size(-63.47f);
        CHECK(camera.orthographic_size == doctest::Approx(-63.47f));
    }

    // QA-006 teaching: Inherited set_2D_mode ignores its argument and must not disturb the minimal camera's own state.
    TEST_CASE("batch6347 default two dimensional hook is a safe no op") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        CHECK_NOTHROW(interface.set_2D_mode(true));
        CHECK_NOTHROW(interface.set_2D_mode(false));
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Inherited set_is_active is inert, whereas a concrete camera can override it.
    TEST_CASE("batch6347 default active setter remains a no op") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.set_is_active(true);
        CHECK_FALSE(interface.get_is_active());
        interface.activate();
        CHECK_FALSE(interface.get_is_active());
    }

    // QA-006 teaching: Matrix references must remain stable across repeated getters for consumers retaining const references.
    TEST_CASE("batch6347 minimal camera matrix references remain stable across repeated access") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        const auto* view = &interface.get_view_matrix();
        const auto* projection = &interface.get_projection_matrix();
        CHECK(&interface.get_view_matrix() == view);
        CHECK(&interface.get_projection_matrix() == projection);
    }

    // QA-006 teaching: The mock's 2D state is observable through its own accessor after virtual setter dispatch.
    TEST_CASE("batch6347 mock camera two dimensional state roundtrips through interface") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.set_2D_mode(true);
        REQUIRE(camera.get_mock_2d_mode());
        interface.set_2D_mode(false);
        CHECK_FALSE(camera.get_mock_2d_mode());
    }

    // QA-006 teaching: Changing the mock's projection mode should be visible through the ICamera getter across transitions.
    TEST_CASE("batch6347 mock camera projection transitions roundtrip through interface") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        REQUIRE(interface.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        interface.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Mock convenience activate/deactivate and the virtual active setter all write one coherent flag.
    TEST_CASE("batch6347 mock camera active state follows helper transition sequence") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.activate();
        REQUIRE(interface.get_is_active());
        interface.deactivate();
        REQUIRE_FALSE(interface.get_is_active());
        interface.set_is_active(true);
        CHECK(interface.get_is_active());
    }

    // QA-006 teaching: A camera owned as ICamera must retain its configured matrix data until destruction.
    TEST_CASE("batch6347 polymorphic camera ownership preserves configured matrices") {
        auto camera = std::make_unique<MockICamera>();
        camera->set_mock_view_matrix(glm::mat4(2.0f));
        camera->set_mock_projection_matrix(glm::mat4(3.0f));
        std::unique_ptr<Salix::ICamera> interface = std::move(camera);
        REQUIRE(interface != nullptr);
        CHECK(interface->get_view_matrix()[0][0] == doctest::Approx(2.0f));
        CHECK(interface->get_projection_matrix()[0][0] == doctest::Approx(3.0f));
    }
}

TEST_SUITE("Salix::rendering::ICameraBatch6847") {
    // QA-006 teaching: Changing minimal projection settings cannot invent a Transform pointer when none is provided.
    TEST_CASE("batch6847 minimal camera transform remains null after projection mutations") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        interface.set_orthographic_size(68.47f);
        CHECK(interface.get_transform() == nullptr);
    }

    // QA-006 teaching: Base lifecycle no-ops remain neutral across repeated calls, not an implicit active-state machine.
    TEST_CASE("batch6847 minimal default activity hooks remain no ops across sequence") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.activate();
        interface.set_is_active(true);
        interface.deactivate();
        CHECK_FALSE(interface.get_is_active());
    }

    // QA-006 teaching: Minimal set_2D_mode must not silently change the configured projection enum.
    TEST_CASE("batch6847 minimal two dimensional hook never rewrites configured projection") {
        Batch1347MinimalCamera camera;
        Salix::ICamera& interface = camera;
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        interface.set_2D_mode(true);
        interface.set_2D_mode(false);
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Orthographic);
    }

    // QA-006 teaching: Projection mode setter in this minimal test implementation must not mutate stored view/projection matrices.
    TEST_CASE("batch6847 minimal projection setter never changes matrix values") {
        Batch1347MinimalCamera camera;
        const glm::mat4 view_before = camera.get_view_matrix();
        const glm::mat4 projection_before = camera.get_projection_matrix();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_view_matrix() == view_before);
        CHECK(camera.get_projection_matrix() == projection_before);
    }

    // QA-006 teaching: State changes cannot invalidate the mock's internally owned Transform address while camera lives.
    TEST_CASE("batch6847 mock transform pointer remains stable across state mutations") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        auto* transform = interface.get_transform();
        REQUIRE(transform != nullptr);
        interface.activate();
        interface.set_2D_mode(true);
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(interface.get_transform() == transform);
    }

    // QA-006 teaching: A negative orthographic size can be transported through the mock for downstream validation; no clamping here.
    TEST_CASE("batch6847 mock orthographic size accepts negative value through interface") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.set_orthographic_size(-68.47f);
        CHECK(camera.get_mock_orthographic_size() == doctest::Approx(-68.47f));
    }

    // QA-006 teaching: 2D flag and projection enum are independent contract values in this fake.
    TEST_CASE("batch6847 mock two dimensional state is independent from projection mode") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.set_2D_mode(true);
        CHECK(camera.get_mock_2d_mode());
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Active flag and projection mode are independent state so camera selection need not change projection.
    TEST_CASE("batch6847 mock active state is independent from projection mode") {
        MockICamera camera;
        Salix::ICamera& interface = camera;
        interface.activate();
        interface.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(interface.get_is_active());
        CHECK(interface.get_projection_mode() == Salix::ProjectionMode::Orthographic);
    }

    // QA-006 teaching: Scalar config mutation must preserve previously injected view/projection matrices.
    TEST_CASE("batch6847 matrix configuration survives unrelated scalar state changes") {
        MockICamera camera;
        camera.set_mock_view_matrix(glm::mat4(4.0f));
        camera.set_mock_projection_matrix(glm::mat4(5.0f));
        camera.set_orthographic_size(68.47f);
        camera.set_2D_mode(true);
        CHECK(camera.get_view_matrix()[0][0] == doctest::Approx(4.0f));
        CHECK(camera.get_projection_matrix()[0][0] == doctest::Approx(5.0f));
    }

    // QA-006 teaching: Two separate MockICamera objects retain independent Transform, matrices and activity state.
    TEST_CASE("batch6847 separate mocks retain independent camera state") {
        MockICamera first;
        MockICamera second;
        first.activate();
        first.set_projection_mode(Salix::ProjectionMode::Orthographic);
        first.set_orthographic_size(68.47f);
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
        CHECK(second.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(second.get_mock_orthographic_size() == doctest::Approx(10.0f));
    }
}
