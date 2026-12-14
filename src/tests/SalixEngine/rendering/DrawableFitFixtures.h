// Test infrastructure: Cross-backend Fit viewport parity fixture. Caller supplies backend-specific
// viewport/pixel callbacks, while this routine fixes aspect-ratio geometry and checks both interior colors
// and clipping at every Fit bar.

// CRI076b: same Fit geometry and interior pixel checks in both backends.
#pragma once
#include <doctest.h>
#include <Salix/math/PlanarDrawablePresentation.h>
#include <Salix/rendering/IRenderer.h>

namespace Cri076b {
    using namespace Salix;
    template<class SetRegion,class VerifyRegion,class Pixel,class Clear>
    // Two strongly different logical aspect ratios force horizontal versus vertical letterboxing.
    // Callback-set viewport and boundary pixel assertions ensure the oversized sprite cannot bleed outside
    // the fitted drawable region.
    void fit_pixels(IRenderer& renderer,ITexture* texture,int dw,int dh,
                    SetRegion set_region,VerifyRegion verify_region,Pixel pixel,Clear clear) {
        // Two deliberately different aspect ratios exercise both kinds
        // of bars and nonzero origins. A real oversized quad must clip
        // at the Fit rectangle, not spill into the rest of the target.
        for(auto size : {glm::ivec2(16,64),glm::ivec2(64,21)}) {
            const auto fit=make_drawable_fit_viewport(size.x,size.y,dw,dh);
            REQUIRE(fit.has_value());
            const auto& r=*fit;
            REQUIRE(r.extent.x>=8);
            REQUIRE(r.extent.y>=8);
            REQUIRE((r.origin.x>0 || r.origin.y>0));
            const PlanarRenderView logical{
                glm::dmat2(glm::dvec2(1,0),glm::dvec2(0,-1)),
                glm::dvec2(size)*.5,glm::dvec2(size)};
            const auto view=make_drawable_planar_view(r,logical);
            REQUIRE(view.has_value());
            PlanarSprite sprite{glm::dmat2(glm::dvec2(2.0*size.x,0),
                                           glm::dvec2(0,2.0*size.y)),
                                {0,0},Color{},SpriteFlip::None};
            clear();
            set_region(r);
            verify_region(r);
            renderer.draw_planar_sprite(texture,sprite,*view);
            verify_region(r);
            // Restore full native viewport before physical readback.
            renderer.set_viewport(0,0,dw,dh);
            const int x=r.origin.x,y=r.origin.y,w=r.extent.x,h=r.extent.y;
            const int qx=w/4,qy=h/4;
            pixel(x+qx,y+qy,255,0,0,2);
            pixel(x+w-qx-1,y+qy,0,255,0,2);
            pixel(x+qx,y+h-qy-1,0,0,255,2);
            pixel(x+w-qx-1,y+h-qy-1,255,255,255,2);
            if (x>0) {
                pixel(x-1,y+qy,0,0,0,0);
                pixel(x,y+qy,255,0,0,2);
            }
            if (x+w<dw) {
                pixel(x+w,y+qy,0,0,0,0);
                pixel(x+w-1,y+qy,0,255,0,2);
            }
            if (y>0) {
                pixel(x+qx,y-1,0,0,0,0);
                pixel(x+qx,y,255,0,0,2);
            }
            if (y+h<dh) {
                pixel(x+qx,y+h,0,0,0,0);
                pixel(x+qx,y+h-1,0,0,255,2);
            }
            // Input and geometry refer to the exact same drawable region.
            const auto input=drawable_to_logical(r,{x+qx+.5,y+qy+.5});
            REQUIRE(input.has_value());
            const auto world=logical_to_world(logical,*input);
            const auto local=world_to_logical(*view,world);
            CHECK(local.x==doctest::Approx(qx+.5));
            CHECK(local.y==doctest::Approx(qy+.5));
        }
    }
}
