// QA-006: DummyCamera is intentionally a non-rendering ICamera placeholder: get_view_matrix/get_projection_matrix return independently owned IDENTITY matrices and set_projection_mode is deliberately ignored; get_projection_mode always reports Perspective.
// Its orthographic_size is only an unvalidated stored scalar, not a calculated ortho projection. Activation/deactivation and the direct setter all update one owned bool independently of matrices. NaN/infinite/negative sizes are transport diagnostics, NOT supported real camera geometry.
// Each instance owns its own Pimpl matrices and size/flag; get_projection_mode returns a shared immutable static enum reference. Inherited get_transform() is null and set_2D_mode is a no-op. No native backend, ECS Camera or GPU pixels are used here.
// =================================================================================
// Filename:    src/Tests/SalixEngine/rendering/DummyCamera.test.cpp
// Description: Contains unit tests for the DummyCamera functions.
// ================================================================================= 
#include <doctest.h>
#include <Salix/rendering/DummyCamera.h>
#include <glm/glm.hpp>
#include <memory>


TEST_SUITE("Salix::rendering::DummyCamera") {
   
        // QA-006 teaching: A newly constructed dummy has owned identity view/projection matrices, Perspective mode, size 10 and inactive flag; it intentionally does no camera calculations.
        TEST_CASE("ensure default behaviour") {
            std::unique_ptr<Salix::DummyCamera> dummy_camera;
            dummy_camera = std::make_unique<Salix::DummyCamera>();

            // A default constructed glm::mat4 is the view matrix.
            glm::mat4 view_matrix{1.0f};
            // Check that the view matrix returns the identity matrix by default.
            CHECK(dummy_camera->get_view_matrix() == view_matrix);

            // Check that the projection matrix returns the identity matrix by default.
            CHECK(dummy_camera->get_projection_matrix() == view_matrix);
            
            // Ensure that calling setters does not change anything.
            dummy_camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
            CHECK(dummy_camera->get_projection_mode() == Salix::ProjectionMode::Perspective);
            
            // Check that the orthographic size is set to the default value of 10.0f;
            CHECK(dummy_camera->get_orthographic_size() == 10.0f);

            // The default return value for a non-implemented virtual method should be predictable.
            CHECK(dummy_camera->get_is_active() == false);
        }
        // QA-006 teaching: set_is_active, deactivate and activate operate on the same flag, not on any renderer state.
        TEST_CASE("toggle activation") {
            std::unique_ptr<Salix::DummyCamera> dummy_camera;
            dummy_camera = std::make_unique<Salix::DummyCamera>();
            // Try setting as active.
            dummy_camera->set_is_active(true);
            CHECK(dummy_camera->get_is_active() == true);
            // Try de-activating the DummyCamera.
            dummy_camera->deactivate();
            CHECK(dummy_camera->get_is_active() == false);

            dummy_camera->activate();
            CHECK(dummy_camera->get_is_active() == true);
        }
        // QA-006 teaching: set_orthographic_size stores the requested scalar exactly without creating an orthographic projection.
        TEST_CASE("correctly set the orthographic size") {
            std::unique_ptr<Salix::DummyCamera> dummy_camera;
            dummy_camera = std::make_unique<Salix::DummyCamera>();

            float new_size = 12.0f;
            dummy_camera->set_orthographic_size(new_size);
            CHECK(dummy_camera->get_orthographic_size() == 12.0f);
        }
}

// Verify stable null-renderer camera contracts through direct and interface dispatch.
TEST_SUITE("Salix::rendering::DummyCameraExtended") {
    // QA-006 teaching: Repeated attempts to switch to Orthographic or back leave the stub's fixed Perspective mode unchanged.
    TEST_CASE("dummy camera projection remains perspective after repeated mode changes") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Activation must not turn the identity view matrix into a positional camera transform.
    TEST_CASE("dummy camera viewport-independent view remains identity when camera is activated") {
        Salix::DummyCamera camera;
        camera.activate();
        CHECK(camera.get_is_active());
        CHECK(camera.get_view_matrix() == glm::mat4(1.f));
    }

    // QA-006 teaching: Deactivation must not recalculate the identity projection matrix.
    TEST_CASE("dummy camera viewport-independent projection remains identity when deactivated") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_projection_matrix() == glm::mat4(1.f));
    }

    // QA-006 teaching: Writing false twice through direct active setter is idempotent.
    TEST_CASE("dummy camera setting active state false is idempotent") {
        Salix::DummyCamera camera;
        camera.set_is_active(false);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Calling activate twice keeps active true until an explicit deactivate occurs.
    TEST_CASE("dummy camera calling activate twice remains active until explicit deactivation") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.activate();
        CHECK(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Size value and active flag are unrelated pieces of Pimpl state.
    TEST_CASE("dummy camera orthographic size can be changed independently of activation") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(32.f);
        camera.activate();
        CHECK(camera.get_orthographic_size() == 32.f);
        camera.deactivate();
        CHECK(camera.get_orthographic_size() == 32.f);
    }

    // QA-006 teaching: Signed size values are stored without changing view/projection: no geometry validation occurs here.
    TEST_CASE("dummy camera size setter retains signed values without modifying matrices") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-6.f);
        CHECK(camera.get_orthographic_size() == -6.f);
        CHECK(camera.get_view_matrix() == glm::mat4(1.f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.f));
    }

    // QA-006 teaching: get_view_matrix and get_projection_matrix return separate stable Pimpl storage, not one aliased matrix.
    TEST_CASE("dummy camera view and projection references have independent stable storage") {
        Salix::DummyCamera camera;
        const glm::mat4* view = &camera.get_view_matrix();
        const glm::mat4* projection = &camera.get_projection_matrix();
        REQUIRE(view != nullptr);
        REQUIRE(projection != nullptr);
        CHECK(view != projection);
        CHECK(view == &camera.get_view_matrix());
        CHECK(projection == &camera.get_projection_matrix());
    }

    // QA-006 teaching: Two independent dummy cameras have separate size/activation state rather than global shared flags.
    TEST_CASE("dummy camera separate cameras maintain isolated activation and orthographic settings") {
        Salix::DummyCamera a, b;
        a.set_orthographic_size(5.f);
        b.set_orthographic_size(20.f);
        a.activate();
        CHECK(a.get_is_active());
        CHECK_FALSE(b.get_is_active());
        CHECK(a.get_orthographic_size() == 5.f);
        CHECK(b.get_orthographic_size() == 20.f);
    }

    // QA-006 teaching: Virtual ICamera calls reach the dummy's inert projection and activation implementations.
    TEST_CASE("dummy camera camera interface virtual dispatch preserves dummy camera guarantees") {
        Salix::DummyCamera camera;
        Salix::ICamera* interface = &camera;
        interface->set_projection_mode(Salix::ProjectionMode::Orthographic);
        interface->set_orthographic_size(7.75f);
        interface->activate();
        CHECK(interface->get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(interface->get_view_matrix() == glm::mat4(1.f));
        CHECK(interface->get_projection_matrix() == glm::mat4(1.f));
        CHECK(interface->get_is_active());
        CHECK(camera.get_orthographic_size() == 7.75f);
    }
}

// Isolated virtual-dispatch and GUI-input state behavioral contracts.
TEST_SUITE("Salix::Batch747::DummyCameraBatch747") {
    // QA-006 teaching: Repeated activation toggles cannot mutate the unchanging Perspective projection mode.
    TEST_CASE("dummy camera can toggle active state repeatedly without altering projection") {
        Salix::DummyCamera c;for(int i=0;i<5;++i){c.activate();CHECK(c.get_is_active());c.deactivate();CHECK_FALSE(c.get_is_active());}CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Direct false assignment overrides a prior activate() because both target one flag.
    TEST_CASE("dummy camera set active false overrides an earlier activate call") {
        Salix::DummyCamera c;c.activate();c.set_is_active(false);CHECK_FALSE(c.get_is_active());CHECK(c.get_view_matrix()==glm::mat4(1.f));
    }

    // QA-006 teaching: Direct true assignment overrides a prior deactivate() on that same flag.
    TEST_CASE("dummy camera set active true overrides an earlier deactivate call") {
        Salix::DummyCamera c;c.deactivate();c.set_is_active(true);CHECK(c.get_is_active());CHECK(c.get_projection_matrix()==glm::mat4(1.f));
    }

    // QA-006 teaching: Zero size is representable in the dummy's scalar field and does not force Orthographic mode.
    TEST_CASE("dummy camera orthographic size accepts zero without changing perspective mode") {
        Salix::DummyCamera c;c.set_orthographic_size(0.f);CHECK(c.get_orthographic_size()==0.f);CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Successive size writes replace the old scalar; no projection update is accumulated.
    TEST_CASE("dummy camera last orthographic assignment wins across multiple updates") {
        Salix::DummyCamera c;c.set_orthographic_size(1.25f);c.set_orthographic_size(2.5f);c.set_orthographic_size(7.75f);CHECK(c.get_orthographic_size()==7.75f);
    }

    // QA-006 teaching: Destroying a temporary instance cannot reset another live camera's stored size.
    TEST_CASE("dummy camera instance destruction cannot reset the next instance size") {
        {Salix::DummyCamera temporary;temporary.set_orthographic_size(123.f);temporary.activate();}Salix::DummyCamera fresh;CHECK(fresh.get_orthographic_size()==10.f);CHECK_FALSE(fresh.get_is_active());
    }

    // QA-006 teaching: Each Pimpl owns its view matrix separately, even though both compare equal to identity.
    TEST_CASE("dummy camera two instances expose distinct internal view matrix storage") {
        Salix::DummyCamera a,b;CHECK(&a.get_view_matrix()!=&b.get_view_matrix());CHECK(a.get_view_matrix()==b.get_view_matrix());
    }

    // QA-006 teaching: Each Pimpl also owns its projection matrix separately, with no shared mutable identity matrix.
    TEST_CASE("dummy camera two instances expose distinct internal projection matrix storage") {
        Salix::DummyCamera a,b;CHECK(&a.get_projection_matrix()!=&b.get_projection_matrix());CHECK(a.get_projection_matrix()==b.get_projection_matrix());
    }

    // QA-006 teaching: ICamera set_projection_mode cannot override the dummy's immutable Perspective return value.
    TEST_CASE("dummy camera mode cannot be changed through its camera interface") {
        Salix::DummyCamera concrete;Salix::ICamera& c=concrete;c.set_projection_mode(Salix::ProjectionMode::Orthographic);CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective);c.set_projection_mode(Salix::ProjectionMode::Perspective);CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Virtual size/activation updates preserve independent state and fixed identity matrices.
    TEST_CASE("dummy camera orthographic and active settings are independent across camera interface dispatch") {
        Salix::DummyCamera concrete;Salix::ICamera& c=concrete;c.set_orthographic_size(0.25f);c.set_is_active(true);CHECK(concrete.get_orthographic_size()==0.25f);CHECK(c.get_is_active());c.deactivate();CHECK_FALSE(c.get_is_active());CHECK(concrete.get_orthographic_size()==0.25f);
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch2147") {
    // QA-006 teaching: Fresh dummy starts inactive with orthographic size 10 without needing a renderer.
    TEST_CASE("batch2147 fresh dummy camera begins inactive with default orthographic size") {
        Salix::DummyCamera c; CHECK_FALSE(c.get_is_active()); CHECK(c.get_orthographic_size()==doctest::Approx(10.0f));
    }
    // QA-006 teaching: Both matrices initially equal glm::mat4(1) regardless of projection setter.
    TEST_CASE("batch2147 fresh dummy camera matrices are identity") {
        Salix::DummyCamera c; CHECK(c.get_view_matrix()==glm::mat4(1.0f)); CHECK(c.get_projection_matrix()==glm::mat4(1.0f));
    }
    // QA-006 teaching: Changing size alone never activates the camera.
    TEST_CASE("batch2147 setting orthographic size does not activate camera") {
        Salix::DummyCamera c; c.set_orthographic_size(42.0f); CHECK(c.get_orthographic_size()==42.0f); CHECK_FALSE(c.get_is_active());
    }
    // QA-006 teaching: Activating the dummy leaves its configured size untouched.
    TEST_CASE("batch2147 activation does not alter orthographic size") {
        Salix::DummyCamera c; c.set_orthographic_size(-12.5f); c.activate(); CHECK(c.get_is_active()); CHECK(c.get_orthographic_size()==-12.5f);
    }
    // QA-006 teaching: Deactivating does not invalidate or rewrite either identity matrix.
    TEST_CASE("batch2147 deactivation does not alter matrices") {
        Salix::DummyCamera c; c.activate(); c.deactivate(); CHECK(c.get_view_matrix()==glm::mat4(1.0f)); CHECK(c.get_projection_matrix()==glm::mat4(1.0f));
    }
    // QA-006 teaching: Repeated direct boolean writes still expose their latest active value.
    TEST_CASE("batch2147 direct active setter can toggle repeatedly") {
        Salix::DummyCamera c; c.set_is_active(true); CHECK(c.get_is_active()); c.set_is_active(false); CHECK_FALSE(c.get_is_active()); c.set_is_active(true); CHECK(c.get_is_active());
    }
    // QA-006 teaching: Orthographic projection request is deliberately ignored by DummyCamera, not a missing capability error.
    TEST_CASE("batch2147 projection setter remains intentional no-op for orthographic request") {
        Salix::DummyCamera c; c.set_projection_mode(Salix::ProjectionMode::Orthographic); CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective);
    }
    // QA-006 teaching: Matrix references remain attached to the same Pimpl fields after scalar/flag edits.
    TEST_CASE("batch2147 matrix references remain stable across state mutations") {
        Salix::DummyCamera c; const auto* view=&c.get_view_matrix(); const auto* projection=&c.get_projection_matrix(); c.activate(); c.set_orthographic_size(2.0f); CHECK(view==&c.get_view_matrix()); CHECK(projection==&c.get_projection_matrix());
    }
    // QA-006 teaching: Independent dummy instances can hold opposite active states without interfering.
    TEST_CASE("batch2147 two cameras retain fully independent active state") {
        Salix::DummyCamera a,b; a.activate(); CHECK(a.get_is_active()); CHECK_FALSE(b.get_is_active()); b.activate(); a.deactivate(); CHECK_FALSE(a.get_is_active()); CHECK(b.get_is_active());
    }
    // QA-006 teaching: ICamera virtual dispatch does not turn the dummy's fixed identity matrices into real projections.
    TEST_CASE("batch2147 interface dispatch keeps matrices identity after all supported mutations") {
        Salix::DummyCamera concrete; Salix::ICamera& c=concrete; c.set_projection_mode(Salix::ProjectionMode::Orthographic); c.set_orthographic_size(3.0f); c.set_is_active(true); CHECK(c.get_view_matrix()==glm::mat4(1.0f)); CHECK(c.get_projection_matrix()==glm::mat4(1.0f)); CHECK(c.get_is_active());
    }
}


#include <cmath>
#include <limits>

TEST_SUITE("Salix::rendering::DummyCameraBatch3047") {
    // QA-006 teaching: Positive infinity size is a raw diagnostic scalar and does not imply a valid camera frustum.
    TEST_CASE("batch3047 orthographic size preserves positive infinity exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size((std::numeric_limits<float>::infinity)());
        CHECK(std::isinf(camera.get_orthographic_size()));
        CHECK(camera.get_orthographic_size() > 0.0f);
    }

    // QA-006 teaching: Negative infinity is also stored verbatim; real projection validation is outside DummyCamera.
    TEST_CASE("batch3047 orthographic size preserves negative infinity exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-(std::numeric_limits<float>::infinity)());
        CHECK(std::isinf(camera.get_orthographic_size()));
        CHECK(camera.get_orthographic_size() < 0.0f);
    }

    // QA-006 teaching: NaN value remains NaN in scalar storage rather than silently resetting default 10.
    TEST_CASE("batch3047 orthographic size preserves NaN diagnostic values") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size((std::numeric_limits<float>::quiet_NaN)());
        CHECK(std::isnan(camera.get_orthographic_size()));
    }

    // QA-006 teaching: Negative zero must preserve IEEE sign bit through the raw float setter/getter.
    TEST_CASE("batch3047 negative zero orthographic size retains its sign bit") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
        CHECK(std::signbit(camera.get_orthographic_size()));
    }

    // QA-006 teaching: Repeated activation cannot invalidate the returned matrix address.
    TEST_CASE("batch3047 matrix references remain stable through repeated activation transitions") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.activate();
        camera.deactivate();
        camera.activate();
        CHECK(view == &camera.get_view_matrix());
        CHECK(projection == &camera.get_projection_matrix());
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: ICamera size setter works through base pointer without implicitly activating the camera.
    TEST_CASE("batch3047 camera interface can change size while inactive without activating camera") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.deactivate();
        camera.set_orthographic_size(3047.5f);
        CHECK_FALSE(camera.get_is_active());
        CHECK(concrete.get_orthographic_size() == doctest::Approx(3047.5f));
    }

    // QA-006 teaching: ICamera active setter cannot overwrite nonfinite size or recompute projection.
    TEST_CASE("batch3047 camera interface can toggle active state without changing extreme size") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_orthographic_size(-9999.25f);
        camera.activate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        CHECK(concrete.get_orthographic_size() == doctest::Approx(-9999.25f));
    }

    // QA-006 teaching: Two cameras assigned equal scalar sizes still own independent state.
    TEST_CASE("batch3047 identical size assignments remain isolated between separate cameras") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(12.25f);
        second.set_orthographic_size(12.25f);
        first.activate();
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
        CHECK(first.get_orthographic_size() == second.get_orthographic_size());
    }

    // QA-006 teaching: Extreme assigned sizes cannot switch the immutable Perspective mode.
    TEST_CASE("batch3047 projection mode remains perspective after extreme orthographic size assignments") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size((std::numeric_limits<float>::max)());
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == (std::numeric_limits<float>::max)());
    }

    // QA-006 teaching: NaN/infinite scalar and activity edits do not change either identity matrix.
    TEST_CASE("batch3047 mutating size and activity never changes identity matrices") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-1234.5f);
        camera.set_is_active(true);
        camera.set_is_active(false);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }
}
TEST_SUITE("Salix::rendering::DummyCameraBatch3747") {
    // QA-006 teaching: ProjectionMode return is one shared static const Perspective reference across instances.
    TEST_CASE("batch3747 projection mode reference is process stable across instances") {
        Salix::DummyCamera first, second;
        const auto* a = &first.get_projection_mode();
        const auto* b = &second.get_projection_mode();
        CHECK(a == b);
        CHECK(*a == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: An invalid ProjectionMode enum request is ignored rather than stored in dummy state.
    TEST_CASE("batch3747 invalid projection mode request remains an intentional no op") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(static_cast<Salix::ProjectionMode>(999));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Largest finite float size is retained without clamping to nominal frustum range.
    TEST_CASE("batch3747 maximum finite orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        const float value = (std::numeric_limits<float>::max)();
        camera.set_orthographic_size(value);
        CHECK(camera.get_orthographic_size() == value);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Lowest finite float size is retained without normalizing to a positive orthographic extent.
    TEST_CASE("batch3747 lowest finite orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        const float value = (std::numeric_limits<float>::lowest)();
        camera.set_orthographic_size(value);
        CHECK(camera.get_orthographic_size() == value);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Writing a finite size after NaN must replace bad diagnostic scalar completely.
    TEST_CASE("batch3747 finite size can recover after NaN diagnostic assignment") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(std::numeric_limits<float>::quiet_NaN());
        REQUIRE(std::isnan(camera.get_orthographic_size()));
        camera.set_orthographic_size(37.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(37.47f));
    }

    // QA-006 teaching: Direct activation writes cannot disturb a previously assigned maximal finite size.
    TEST_CASE("batch3747 direct active setter leaves maximum finite size unchanged") {
        Salix::DummyCamera camera;
        const float value = (std::numeric_limits<float>::max)();
        camera.set_orthographic_size(value);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
        CHECK(camera.get_orthographic_size() == value);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_orthographic_size() == value);
    }

    // QA-006 teaching: ICamera virtual projection setter is intentionally no-op even for unrecognized modes.
    TEST_CASE("batch3747 interface dispatch keeps invalid projection request as no op") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        camera.set_projection_mode(static_cast<Salix::ProjectionMode>(-1));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: All sixteen entries of identity view and projection remain unchanged through unusual scalar edits.
    TEST_CASE("batch3747 all identity matrix components survive extreme state mutations") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-std::numeric_limits<float>::infinity());
        camera.activate();
        const auto& view = camera.get_view_matrix();
        const auto& projection = camera.get_projection_matrix();
        const glm::mat4 identity(1.0f);
        for (int column = 0; column < 4; ++column) {
            for (int row = 0; row < 4; ++row) {
                CHECK(view[column][row] == identity[column][row]);
                CHECK(projection[column][row] == identity[column][row]);
            }
        }
    }

    // QA-006 teaching: Destroying one dummy cannot clear or reset a surviving camera's Pimpl fields.
    TEST_CASE("batch3747 destroying one camera cannot affect another retained camera state") {
        Salix::DummyCamera survivor;
        survivor.set_orthographic_size(74.37f);
        survivor.activate();
        {
            Salix::DummyCamera temporary;
            temporary.set_orthographic_size(-3747.0f);
            temporary.deactivate();
        }
        CHECK(survivor.get_is_active());
        CHECK(survivor.get_orthographic_size() == doctest::Approx(74.37f));
    }

    // QA-006 teaching: Copying a size value into another camera does not link later scalar mutations.
    TEST_CASE("batch3747 copying scalar size value between cameras never aliases later mutations") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(12.5f);
        second.set_orthographic_size(first.get_orthographic_size());
        first.set_orthographic_size(99.0f);
        CHECK(first.get_orthographic_size() == doctest::Approx(99.0f));
        CHECK(second.get_orthographic_size() == doctest::Approx(12.5f));
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch4147") {
    // QA-006 teaching: Default construction combines identity matrices, size 10, Perspective and inactive.
    TEST_CASE("batch4147 fresh dummy camera combines identity matrices default size and inactive state") {
        Salix::DummyCamera camera;
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Explicit active flag toggle does not recalculate orthographic scalar value.
    TEST_CASE("batch4147 direct active setter toggles without changing orthographic size") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(14.147f);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_orthographic_size() == doctest::Approx(14.147f));
    }

    // QA-006 teaching: Projection mode changes remain ignored because DummyCamera is not a real Camera implementation.
    TEST_CASE("batch4147 projection mode requests remain intentional no ops") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Stable matrix references stay attached to Pimpl through size/flag operations.
    TEST_CASE("batch4147 matrix reference addresses remain stable across scalar mutations") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(-4.147f);
        camera.activate();
        camera.deactivate();
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
    }

    // QA-006 teaching: Two dummy instances keep their own active and size fields independently.
    TEST_CASE("batch4147 separate cameras keep activation and size state independent") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(1.0f);
        second.set_orthographic_size(2.0f);
        first.activate();
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
        CHECK(first.get_orthographic_size() == doctest::Approx(1.0f));
        CHECK(second.get_orthographic_size() == doctest::Approx(2.0f));
    }

    // QA-006 teaching: Zero size assignment remains scalar only; both identity matrices persist.
    TEST_CASE("batch4147 zero orthographic size leaves matrices identity") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Negative size is preserved literally without silently validating a rendered frustum.
    TEST_CASE("batch4147 negative orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-4147.25f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-4147.25f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Repeated activate calls are idempotent, not a counter or nested active lease.
    TEST_CASE("batch4147 repeated activate calls remain active until explicit deactivate") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.activate();
        camera.activate();
        CHECK(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: ICamera virtual calls retain the same inert camera behavior as concrete accessors.
    TEST_CASE("batch4147 ICamera virtual dispatch preserves dummy guarantees") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(41.47f);
        camera.activate();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_is_active());
        CHECK(concrete.get_orthographic_size() == doctest::Approx(41.47f));
    }

    // QA-006 teaching: Destroying a temporary dummy does not alter the state of an unrelated survivor.
    TEST_CASE("batch4147 temporary camera destruction cannot change survivor state") {
        Salix::DummyCamera survivor;
        survivor.set_orthographic_size(7.5f);
        survivor.activate();
        {
            Salix::DummyCamera temporary;
            temporary.set_orthographic_size(-99.0f);
            temporary.deactivate();
        }
        CHECK(survivor.get_is_active());
        CHECK(survivor.get_orthographic_size() == doctest::Approx(7.5f));
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch4547") {
    // QA-006 teaching: Repeated get_projection_mode calls return the same immutable static reference.
    TEST_CASE("batch4547 projection mode reference remains stable across repeated calls") {
        Salix::DummyCamera camera;
        const auto* first = &camera.get_projection_mode();
        const auto* second = &camera.get_projection_mode();
        CHECK(first == second);
        CHECK(*first == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Negative-zero size preserves sign bit; raw setter is not a range validator.
    TEST_CASE("batch4547 negative zero orthographic size preserves sign bit") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-0.0f);
        const float value = camera.get_orthographic_size();
        CHECK(value == 0.0f);
        CHECK(std::signbit(value));
    }

    // QA-006 teaching: Positive infinity stays a diagnostic value after setter.
    TEST_CASE("batch4547 positive infinity orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(std::numeric_limits<float>::infinity());
        CHECK(std::isinf(camera.get_orthographic_size()));
        CHECK(camera.get_orthographic_size() > 0.0f);
    }

    // QA-006 teaching: Negative infinity stays a diagnostic value after setter.
    TEST_CASE("batch4547 negative infinity orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-std::numeric_limits<float>::infinity());
        CHECK(std::isinf(camera.get_orthographic_size()));
        CHECK(camera.get_orthographic_size() < 0.0f);
    }

    // QA-006 teaching: Activation/deactivation cannot silently sanitize or replace an earlier NaN size.
    TEST_CASE("batch4547 NaN orthographic size survives activation transitions") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(std::numeric_limits<float>::quiet_NaN());
        camera.activate();
        REQUIRE(camera.get_is_active());
        CHECK(std::isnan(camera.get_orthographic_size()));
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        CHECK(std::isnan(camera.get_orthographic_size()));
    }

    // QA-006 teaching: Repeated deactivate calls always finish inactive without affecting matrix state.
    TEST_CASE("batch4547 repeated deactivate calls remain idempotently inactive") {
        Salix::DummyCamera camera;
        camera.deactivate();
        camera.deactivate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Direct setter and convenience activate/deactivate all manipulate one consistent state flag.
    TEST_CASE("batch4547 direct active setter and convenience methods operate on same state") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Matrix reference addresses remain stable even if size is infinite or NaN.
    TEST_CASE("batch4547 matrix references remain stable through nonfinite size assignment") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(std::numeric_limits<float>::quiet_NaN());
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
        CHECK(*view == glm::mat4(1.0f));
        CHECK(*projection == glm::mat4(1.0f));
    }

    // QA-006 teaching: Different cameras can hold opposite activation and infinity values independently.
    TEST_CASE("batch4547 separate cameras retain opposite activity and infinity size state") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(std::numeric_limits<float>::infinity());
        second.set_orthographic_size(-std::numeric_limits<float>::infinity());
        first.activate();
        second.deactivate();
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
        CHECK(first.get_orthographic_size() > 0.0f);
        CHECK(second.get_orthographic_size() < 0.0f);
    }

    // QA-006 teaching: ICamera dispatch must reject even invalid mode requests by remaining fixed Perspective.
    TEST_CASE("batch4547 ICamera invalid projection request remains a no op") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(static_cast<Salix::ProjectionMode>(4547));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch4747") {
    // QA-006 teaching: Maximum finite size is recorded exactly, not coerced to ten.
    TEST_CASE("batch4747 maximum finite orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        const float value = (std::numeric_limits<float>::max)();
        camera.set_orthographic_size(value);
        CHECK(camera.get_orthographic_size() == value);
    }

    // QA-006 teaching: Lowest finite float is retained exactly rather than clamped to zero.
    TEST_CASE("batch4747 lowest finite orthographic size is stored verbatim") {
        Salix::DummyCamera camera;
        const float value = (std::numeric_limits<float>::lowest)();
        camera.set_orthographic_size(value);
        CHECK(camera.get_orthographic_size() == value);
    }

    // QA-006 teaching: After multiple size assignments only final explicitly written float is visible.
    TEST_CASE("batch4747 repeated size assignments retain only final requested scalar") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(1.0f);
        camera.set_orthographic_size(-2.0f);
        camera.set_orthographic_size(47.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.47f));
    }

    // QA-006 teaching: Setting size cannot flip active from true to false or vice versa.
    TEST_CASE("batch4747 changing size never changes active state") {
        Salix::DummyCamera camera;
        camera.activate();
        REQUIRE(camera.get_is_active());
        camera.set_orthographic_size(-4747.0f);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Activation transitions cannot reset previously stored size.
    TEST_CASE("batch4747 changing active state never changes configured size") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(74.47f);
        camera.set_is_active(true);
        camera.set_is_active(false);
        CHECK(camera.get_orthographic_size() == doctest::Approx(74.47f));
    }

    // QA-006 teaching: Two cameras' view matrix references refer to distinct owned allocations.
    TEST_CASE("batch4747 separate cameras own distinct view matrix storage") {
        Salix::DummyCamera first, second;
        CHECK(&first.get_view_matrix() != &second.get_view_matrix());
        CHECK(first.get_view_matrix() == glm::mat4(1.0f));
        CHECK(second.get_view_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Two cameras' projection references also remain distinct despite identical identity values.
    TEST_CASE("batch4747 separate cameras own distinct projection matrix storage") {
        Salix::DummyCamera first, second;
        CHECK(&first.get_projection_matrix() != &second.get_projection_matrix());
        CHECK(first.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(second.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: get_projection_mode uses one shared immutable enum value across Pimpl instances.
    TEST_CASE("batch4747 projection mode reference is shared immutable dummy perspective value") {
        Salix::DummyCamera first, second;
        const auto* first_mode = &first.get_projection_mode();
        const auto* second_mode = &second.get_projection_mode();
        CHECK(first_mode == second_mode);
        CHECK(*first_mode == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Invalid projection request does not touch size, active state or matrix values.
    TEST_CASE("batch4747 invalid projection mode request leaves size activity and matrices untouched") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(4.747f);
        camera.activate();
        camera.set_projection_mode(static_cast<Salix::ProjectionMode>(-4747));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == doctest::Approx(4.747f));
        CHECK(camera.get_is_active());
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: ICamera active setter and helper functions must converge on the same bool flag.
    TEST_CASE("batch4747 ICamera active setter and convenience methods share one underlying flag") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_is_active(true);
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        camera.activate();
        CHECK(camera.get_is_active());
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch5147") {
    // QA-006 teaching: Constructor always sets size/active/matrix defaults without dependency on SDL.
    TEST_CASE("batch5147 constructor exposes complete immutable camera defaults") {
        Salix::DummyCamera camera;
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Zero orthographic size is stored exactly although no true orthographic matrix is constructed.
    TEST_CASE("batch5147 zero orthographic size is stored exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
    }

    // QA-006 teaching: Negative orthographic size remains a diagnostic value rather than an implied inverted camera.
    TEST_CASE("batch5147 negative orthographic size is stored exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-51.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-51.47f));
    }

    // QA-006 teaching: Calling activate more than once has no additional side effects.
    TEST_CASE("batch5147 repeated activation is idempotent") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.activate();
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Calling deactivate repeatedly remains idempotent even after prior activation.
    TEST_CASE("batch5147 repeated deactivation is idempotent after activation") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.deactivate();
        camera.deactivate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Direct active setter sequence returns the final bool value written.
    TEST_CASE("batch5147 explicit active setter sequence retains final state only") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        camera.set_is_active(false);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Ignored projection setter leaves both scalar and active fields as they were.
    TEST_CASE("batch5147 ignored projection mode setter never changes size or activity") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(51.47f);
        camera.activate();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == doctest::Approx(51.47f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Matrix reference addresses must survive both size and active state mutations.
    TEST_CASE("batch5147 matrix reference addresses remain stable through scalar and activity changes") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(14.7f);
        camera.activate();
        camera.deactivate();
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
        CHECK(*view == glm::mat4(1.0f));
        CHECK(*projection == glm::mat4(1.0f));
    }

    // QA-006 teaching: Separate Pimpl allocations yield independent matrix storage and flags.
    TEST_CASE("batch5147 separate cameras own distinct matrices and independent activity flags") {
        Salix::DummyCamera first, second;
        first.activate();
        second.deactivate();
        CHECK(&first.get_view_matrix() != &second.get_view_matrix());
        CHECK(&first.get_projection_matrix() != &second.get_projection_matrix());
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
    }

    // QA-006 teaching: Polymorphic ICamera setter/getter requests reach the dummy's simple size and active implementations.
    TEST_CASE("batch5147 ICamera virtual configuration reaches size and active implementations") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_orthographic_size(5.147f);
        camera.set_is_active(true);
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(concrete.get_orthographic_size() == doctest::Approx(5.147f));
        CHECK(camera.get_is_active());
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch5547") {
    // QA-006 teaching: Default instance remains Perspective with identity matrices despite tests using it as a camera interface.
    TEST_CASE("batch5547 constructor retains perspective mode and identity matrices") {
        Salix::DummyCamera camera;
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Positive size replacement simply stores scalar, without camera matrix rebuild.
    TEST_CASE("batch5547 positive orthographic size replacement stores exact value") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(55.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(55.47f));
    }

    // QA-006 teaching: Multiple size replacements retain only the latest float value.
    TEST_CASE("batch5547 repeated orthographic size replacements retain final value") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(1.0f);
        camera.set_orthographic_size(-2.0f);
        camera.set_orthographic_size(55.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(55.47f));
    }

    // QA-006 teaching: Alternating set_is_active operations retain the latest flag, not historical toggles.
    TEST_CASE("batch5547 active setter can alternate repeatedly") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        camera.set_is_active(false);
        camera.set_is_active(true);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Calling activate after explicit false must mark camera active.
    TEST_CASE("batch5547 activate after explicit false sets active") {
        Salix::DummyCamera camera;
        camera.set_is_active(false);
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Calling deactivate after explicit true must mark camera inactive.
    TEST_CASE("batch5547 deactivate after explicit true clears active") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Attempted projection mode change cannot mutate identity matrix storage.
    TEST_CASE("batch5547 ignored projection setter preserves identity matrices") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Scalar edits preserve the view and projection matrix references.
    TEST_CASE("batch5547 scalar changes preserve matrix reference identity") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(55.47f);
        camera.set_is_active(true);
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
    }

    // QA-006 teaching: One dummy instance's flags and scalar cannot alter a separate instance.
    TEST_CASE("batch5547 separate cameras retain independent size and activity") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(55.0f);
        first.activate();
        second.set_orthographic_size(47.0f);
        second.deactivate();
        CHECK(first.get_orthographic_size() == doctest::Approx(55.0f));
        CHECK(second.get_orthographic_size() == doctest::Approx(47.0f));
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
    }

    // QA-006 teaching: ICamera virtual dispatch retains dummy's fixed mode even after configuration calls.
    TEST_CASE("batch5547 ICamera dispatch preserves dummy projection contract") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(5.547f);
        camera.activate();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(concrete.get_orthographic_size() == doctest::Approx(5.547f));
        CHECK(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch5947") {
    // QA-006 teaching: New dummy reports fixed Perspective, identity matrices and inactive state.
    TEST_CASE("batch5947 constructor exposes identity matrices perspective mode and inactive state") {
        Salix::DummyCamera camera;
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: A zero assigned size remains zero; no implicit default fallback occurs.
    TEST_CASE("batch5947 zero orthographic size is stored exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
    }

    // QA-006 teaching: Negative assigned size remains signed; no clamping occurs at value layer.
    TEST_CASE("batch5947 negative orthographic size is stored exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-59.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-59.47f));
    }

    // QA-006 teaching: Repeated scalar writes retain the final requested size.
    TEST_CASE("batch5947 repeated size replacement retains final value") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(1.0f);
        camera.set_orthographic_size(-2.0f);
        camera.set_orthographic_size(59.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(59.47f));
    }

    // QA-006 teaching: Direct activation toggles preserve final requested state after multiple changes.
    TEST_CASE("batch5947 explicit active setter alternates and retains final state") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        camera.set_is_active(false);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Convenience activate/deactivate are idempotent wrappers over same flag.
    TEST_CASE("batch5947 activate and deactivate remain idempotent") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.activate();
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection mode setter leaves the static Perspective selection unchanged.
    TEST_CASE("batch5947 projection mode setter preserves dummy perspective contract") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Matrix reference identity is stable across scalar and activity transitions.
    TEST_CASE("batch5947 matrix references remain stable through scalar and activity changes") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(59.47f);
        camera.activate();
        camera.deactivate();
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
        CHECK(*view == glm::mat4(1.0f));
        CHECK(*projection == glm::mat4(1.0f));
    }

    // QA-006 teaching: Two cameras retain independent activation and orthographic settings.
    TEST_CASE("batch5947 separate cameras keep size and activity independent") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(59.0f);
        first.activate();
        second.set_orthographic_size(47.0f);
        second.deactivate();
        CHECK(first.get_orthographic_size() == doctest::Approx(59.0f));
        CHECK(second.get_orthographic_size() == doctest::Approx(47.0f));
        CHECK(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
    }

    // QA-006 teaching: ICamera virtual methods do not change fixed projection or inactive/active storage semantics.
    TEST_CASE("batch5947 ICamera dispatch preserves dummy projection and activity behavior") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(5.947f);
        camera.activate();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(concrete.get_orthographic_size() == doctest::Approx(5.947f));
        CHECK(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch6047") {
    // QA-006 teaching: Writing negative/positive/zero size sequentially leaves exactly the final zero.
    TEST_CASE("batch6047 signed size replacements retain final zero exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(60.47f);
        camera.set_orthographic_size(-47.06f);
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
    }

    // QA-006 teaching: set_is_active(false) overrides a preceding activate action.
    TEST_CASE("batch6047 explicit inactive setter overrides prior activation") {
        Salix::DummyCamera camera;
        camera.activate();
        REQUIRE(camera.get_is_active());
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: activate overrides an explicit inactive flag with true.
    TEST_CASE("batch6047 activate overrides prior explicit inactive state") {
        Salix::DummyCamera camera;
        camera.set_is_active(false);
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: deactivate overrides an explicit true flag with false.
    TEST_CASE("batch6047 deactivate overrides prior explicit active state") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Repeating Orthographic requests still yields static Perspective; setter is not a projection generator.
    TEST_CASE("batch6047 repeated ignored orthographic projection requests remain perspective") {
        Salix::DummyCamera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Changing raw size cannot change either identity view/projection matrix.
    TEST_CASE("batch6047 size changes never modify identity matrices") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(6.047f);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
        camera.set_orthographic_size(-60.47f);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Changing active state cannot change orthographic_size scalar.
    TEST_CASE("batch6047 activity changes never modify configured orthographic size") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(47.06f);
        camera.activate();
        camera.deactivate();
        camera.set_is_active(true);
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.06f));
    }

    // QA-006 teaching: Even with equal matrix contents, each dummy owns distinct reference addresses for both matrices.
    TEST_CASE("batch6047 separate cameras own distinct matrix references with equal identity values") {
        Salix::DummyCamera first, second;
        CHECK(&first.get_view_matrix() != &second.get_view_matrix());
        CHECK(&first.get_projection_matrix() != &second.get_projection_matrix());
        CHECK(first.get_view_matrix() == second.get_view_matrix());
        CHECK(first.get_projection_matrix() == second.get_projection_matrix());
    }

    // QA-006 teaching: ICamera dispatch stores the passed scalar but still reports fixed Perspective.
    TEST_CASE("batch6047 ICamera dispatch stores size while preserving dummy perspective behavior") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_orthographic_size(-6.047f);
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(concrete.get_orthographic_size() == doctest::Approx(-6.047f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: A fresh second dummy remains independent after arbitrary changes to the first's Pimpl.
    TEST_CASE("batch6047 fresh instances remain independent after one is fully mutated") {
        Salix::DummyCamera mutated, fresh;
        mutated.set_orthographic_size(-60.47f);
        mutated.activate();
        mutated.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(mutated.get_orthographic_size() == doctest::Approx(-60.47f));
        CHECK(mutated.get_is_active());
        CHECK(fresh.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK_FALSE(fresh.get_is_active());
        CHECK(fresh.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch6147") {
    // QA-006 teaching: Repeated true writes are idempotent and leave state active.
    TEST_CASE("batch6147 repeated true active setter remains active") {
        Salix::DummyCamera camera;
        camera.set_is_active(true);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Repeated false writes are idempotent and leave state inactive.
    TEST_CASE("batch6147 repeated false active setter remains inactive") {
        Salix::DummyCamera camera;
        camera.set_is_active(false);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Size edits preserve the projection matrix reference identity.
    TEST_CASE("batch6147 size mutation preserves projection matrix reference identity") {
        Salix::DummyCamera camera;
        const auto* projection = &camera.get_projection_matrix();
        camera.set_orthographic_size(61.47f);
        CHECK(&camera.get_projection_matrix() == projection);
        CHECK(*projection == glm::mat4(1.0f));
    }

    // QA-006 teaching: Ignored projection mode changes preserve view matrix reference identity.
    TEST_CASE("batch6147 ignored projection mutation preserves view matrix reference identity") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(&camera.get_view_matrix() == view);
        CHECK(*view == glm::mat4(1.0f));
    }

    // QA-006 teaching: Activation toggles preserve both matrix object identities.
    TEST_CASE("batch6147 activity mutations preserve both matrix reference identities") {
        Salix::DummyCamera camera;
        const auto* view = &camera.get_view_matrix();
        const auto* projection = &camera.get_projection_matrix();
        camera.activate();
        camera.deactivate();
        camera.set_is_active(true);
        CHECK(&camera.get_view_matrix() == view);
        CHECK(&camera.get_projection_matrix() == projection);
    }

    // QA-006 teaching: Independent cameras retain their distinct last assigned sizes.
    TEST_CASE("batch6147 separate cameras keep orthographic sizes independent after replacements") {
        Salix::DummyCamera first, second;
        first.set_orthographic_size(61.0f);
        second.set_orthographic_size(47.0f);
        first.set_orthographic_size(-14.0f);
        CHECK(first.get_orthographic_size() == doctest::Approx(-14.0f));
        CHECK(second.get_orthographic_size() == doctest::Approx(47.0f));
    }

    // QA-006 teaching: Independent cameras retain separate active flags through opposite toggles.
    TEST_CASE("batch6147 separate cameras keep activity independent through opposite transitions") {
        Salix::DummyCamera first, second;
        first.activate();
        second.deactivate();
        REQUIRE(first.get_is_active());
        REQUIRE_FALSE(second.get_is_active());
        first.deactivate();
        second.activate();
        CHECK_FALSE(first.get_is_active());
        CHECK(second.get_is_active());
    }

    // QA-006 teaching: ICamera activation methods and direct setter update same owned flag through virtual dispatch.
    TEST_CASE("batch6147 ICamera active setters and helpers reach dummy state") {
        Salix::DummyCamera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_is_active(true);
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        REQUIRE_FALSE(camera.get_is_active());
        camera.activate();
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Projection remains static Perspective after any scalar/active configuration.
    TEST_CASE("batch6147 dummy remains perspective after scalar and activity mutation") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-61.47f);
        camera.activate();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-61.47f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: New independent peer starts with unmodified defaults despite mutation of another dummy.
    TEST_CASE("batch6147 fresh peer matrices and defaults survive other instance mutation") {
        Salix::DummyCamera mutated, fresh;
        mutated.set_orthographic_size(61.47f);
        mutated.activate();
        mutated.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(fresh.get_view_matrix() == glm::mat4(1.0f));
        CHECK(fresh.get_projection_matrix() == glm::mat4(1.0f));
        CHECK(fresh.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(fresh.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK_FALSE(fresh.get_is_active());
    }
}

TEST_SUITE("Salix::rendering::DummyCameraBatch6847") {
    // QA-006 teaching: Inherited get_transform returns null because DummyCamera is not an Entity-owned Transform.
    TEST_CASE("batch6847 inherited transform accessor remains null") {
        Salix::DummyCamera camera;
        Salix::ICamera& interface = camera;
        CHECK(interface.get_transform() == nullptr);
    }

    // QA-006 teaching: Inherited set_2D_mode is intentionally a harmless no-op; no actual projection is created.
    TEST_CASE("batch6847 inherited two dimensional hook is a safe no op") {
        Salix::DummyCamera camera;
        camera.set_2D_mode(true);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        camera.set_2D_mode(false);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: The fixed Perspective enum reference is stable and not mutable by callers.
    TEST_CASE("batch6847 projection mode reference remains stable and perspective") {
        Salix::DummyCamera camera;
        const auto* first = &camera.get_projection_mode();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto* second = &camera.get_projection_mode();
        CHECK(first == second);
        CHECK(*first == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Zero size is stored verbatim without creating a degenerate projection matrix.
    TEST_CASE("batch6847 orthographic size accepts zero exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Negative finite size is stored verbatim, without converting into a valid orthographic view.
    TEST_CASE("batch6847 orthographic size accepts negative finite value exactly") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(-68.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-68.47f));
    }

    // QA-006 teaching: Inherited 2D hook leaves identity matrices unchanged after toggling it.
    TEST_CASE("batch6847 two dimensional hook leaves identity matrices unchanged") {
        Salix::DummyCamera camera;
        camera.set_2D_mode(true);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_projection_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Activation transitions cannot alter stored orthographic_size.
    TEST_CASE("batch6847 activity changes never rewrite orthographic size") {
        Salix::DummyCamera camera;
        camera.set_orthographic_size(68.47f);
        camera.activate();
        camera.deactivate();
        CHECK(camera.get_orthographic_size() == doctest::Approx(68.47f));
    }

    // QA-006 teaching: Two dummy cameras return distinct matrix object addresses even though contents both equal identity.
    TEST_CASE("batch6847 separate cameras own distinct matrix storage") {
        Salix::DummyCamera first;
        Salix::DummyCamera second;
        CHECK(&first.get_view_matrix() != &second.get_view_matrix());
        CHECK(&first.get_projection_matrix() != &second.get_projection_matrix());
    }

    // QA-006 teaching: Ignored projection mode setter cannot inadvertently change active flag.
    TEST_CASE("batch6847 ignored projection mutation never changes active state") {
        Salix::DummyCamera camera;
        camera.activate();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_is_active());
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Polymorphic ICamera retains the same scalar/flag semantics and inert identity matrix.
    TEST_CASE("batch6847 polymorphic interface preserves dummy scalar and active behavior") {
        std::unique_ptr<Salix::ICamera> interface = std::make_unique<Salix::DummyCamera>();
        interface->set_orthographic_size(68.47f);
        interface->activate();
        CHECK(interface->get_is_active());
        CHECK(interface->get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(interface->get_view_matrix() == glm::mat4(1.0f));
    }
}
