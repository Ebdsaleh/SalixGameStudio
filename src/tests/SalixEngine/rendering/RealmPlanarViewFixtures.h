// Test infrastructure: Selected-camera planar view scenario shared by actual native renderer tests. The
// fixture intentionally chooses an authored hidden camera and verifies selected view policy, submission
// counts and rolled-camera pixel orientation.

#pragma once
#include <Tests/SalixEngine/rendering/PlanarPresentationPassFixtures.h>

namespace Cri076d {
    using namespace Salix;
    template<class Pixel,class Sentinel>
    // Creates an authored Camera entity, records its stable main-camera ID, presents the Realm and checks
    // scene pixels. Subsequent 180-degree roll demonstrates selected camera orientation without changing
    // sprite UVs.
    void camera_pixels(IRenderer& renderer,const std::filesystem::path& path,
                       int w,int h,Pixel pixel,Sentinel sentinel) {
        Cri076c::AuthoredPass authored(renderer,path);
        auto* camera_entity=authored.realm.create_entity("MainCamera");
        auto* camera=camera_entity->add_element<Camera>();
        REQUIRE(camera);
        camera->set_projection_mode(ProjectionMode::Orthographic);
        camera->set_orthographic_size(6.4f);
        camera_entity->get_transform()->set_position(0,0,10);
        authored.realm.set_main_camera_entity(camera_entity->get_id());
        camera_entity->set_visible(false);
        const auto fit=make_drawable_fit_viewport(32,64,w,h);
        REQUIRE(fit.has_value());

        auto result=present_planar_realm(authored.realm,renderer,*fit);
        CHECK(result.camera.source==RealmPlanarViewSource::SelectedCamera);
        REQUIRE(result.camera.view.has_value());
        REQUIRE(result.submission.has_value());
        CHECK(result.submission->valid_input);
        CHECK(result.submission->submitted==1);
        CHECK(result.submission->rejected==0);
        Cri076c::expect_pixels(*fit,pixel);

        // Roll 180 degrees: opposite corners exchange colors.
        camera_entity->get_transform()->set_rotation(0,0,180);
        result=present_planar_realm(authored.realm,renderer,*fit);
        REQUIRE(result.submission.has_value());
        CHECK(result.submission->submitted==1);
        const int x=fit->origin.x,y=fit->origin.y,
                  rw=fit->extent.x,rh=fit->extent.y;
        pixel(x+rw/4,y+rh/4,255,255,255,2);
        pixel(x+3*rw/4,y+3*rh/4,255,0,0,2);
        CHECK_FALSE(camera->get_is_active());

        // Explicitly invalid selection must not clear even a sentinel target.
        sentinel();
        camera->set_projection_mode(ProjectionMode::Perspective);
        result=present_planar_realm(authored.realm,renderer,*fit);
        CHECK(result.camera.source==RealmPlanarViewSource::InvalidView);
        CHECK_FALSE(result.submission.has_value());
        pixel(w/2,h/2,255,0,255,0);

        // Remove selection: fallback uses world origin at bottom left.
        // Original sprite spans [-1.6,1.6] x [-3.2,3.2], so only the
        // upper-right quarter appears at lower left of the logical canvas.
        authored.realm.set_main_camera_entity(SimpleGuid{});
        result=present_planar_realm(authored.realm,renderer,*fit);
        CHECK(result.camera.source==RealmPlanarViewSource::DefaultFraming);
        REQUIRE(result.submission.has_value());
        CHECK(result.submission->submitted==1);
        pixel(x+rw/4,y+3*rh/4,0,255,0,2);
        pixel(x+3*rw/4,y+rh/4,0,0,0,0);
    }
}
