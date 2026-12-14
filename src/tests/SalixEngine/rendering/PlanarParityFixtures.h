// Test infrastructure: Identical native raster expectations reused by SDL and OpenGL renderer suites.
// Callback-based pixel checks isolate shared geometry rules from backend-specific readback, rather than
// replacing real renderer execution.

// Shared native pixel scenarios: identical geometry and expected interior RGB.
#pragma once
#include <doctest.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/ecs/Entity.h>
#include <fstream>
#include <filesystem>

namespace Cri074c {
    using namespace Salix;

    // Establishes a logical view centered in the drawable with a Y-down raster transform; native pixel
    // expectations are expressed relative to this frame.
    inline PlanarRenderView centered(int w,int h) {
        return {glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                {w/2,h/2},{w,h}};
    }

    // Creates one baseline sprite transform and no UV flip, reused to compare alpha and composition policy
    // between renderers.
    inline PlanarSprite square() {
        return {glm::dmat2(2.4),{0,0},Color{},SpriteFlip::None};
    }

    // Uncompressed 32-bit TGA, top-left origin, eight alpha bits.
    // Identical authored image bytes go through the normal loaders.
    // Writes an uncompressed 8x8 BGRA TGA with explicit top-left origin and alpha values. A real loader
    // consumes these bytes; the temporary file is owned by the calling fixture.
    inline void write_alpha_image(const std::filesystem::path& path) {
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        REQUIRE(out.is_open());
        const unsigned char header[18]={0,0,2,0,0,0,0,0,0,0,0,0,8,0,8,0,32,0x28};
        const unsigned char bgra[4][4]={{0,0,255,255},{0,255,0,128},
                                         {255,0,255,0},{255,255,255,255}};
        out.write(reinterpret_cast<const char*>(header),sizeof(header));
        for(int y=0;y<8;++y)
            for(int x=0;x<8;++x)
                out.write(reinterpret_cast<const char*>(bgra[(y>=4?2:0)+(x>=4?1:0)]),4);
        out.close();
        REQUIRE(out.good());
    }

    template<class Pixel,class Clear>
    // Submits overlapping translucent sprites, then verifies draw order and straight-alpha color
    // accumulation through caller-supplied pixel readback.
    void overlap(IRenderer& renderer,ITexture* texture,int w,int h,Pixel pixel,Clear clear) {
        const auto view=centered(w,h);
        auto red=square(),blue=square();
        red.tint=Color{1,0,0,1};
        blue.tint=Color{0,0,1,.5f};
        renderer.draw_planar_sprite(texture,red,view);
        renderer.draw_planar_sprite(texture,blue,view);
        pixel(w/2+6,h/2+6,127,0,128,2);
        pixel(w/2+16,h/2+6,0,0,0,0);
        clear();
        renderer.draw_planar_sprite(texture,blue,view);
        renderer.draw_planar_sprite(texture,red,view);
        pixel(w/2+6,h/2+6,255,0,0,1);
    }

    template<class Pixel>
    // Exercises source-texture alpha including fully transparent texels; verifies background pixels survive
    // blend operations.
    void texture_alpha(IRenderer& renderer,ITexture* texture,int w,int h,Pixel pixel) {
        renderer.draw_planar_sprite(texture,square(),centered(w,h));
        pixel(w/2-6,h/2-6,255,0,0,1);
        pixel(w/2+6,h/2-6,0,128,127,2);
        pixel(w/2-6,h/2+6,0,0,255,1);
        pixel(w/2+6,h/2+6,255,255,255,1);
        pixel(w/2+16,h/2,0,0,255,1);
    }

    template<class Pixel,class Clear>
    // Compares facing-camera orientation with UV image flips so a reflected world transform does not
    // accidentally mirror texture coordinates twice.
    void reflection(IRenderer& renderer,ITexture* texture,int w,int h,Pixel pixel,Clear clear) {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        camera.set_projection_mode(ProjectionMode::Orthographic);
        camera.set_orthographic_size(h/10.0f);
        owner.get_transform()->set_position(0,0,-10);
        owner.get_transform()->set_rotation(0,180,0);
        const auto view=resolve_planar_camera_view(camera,w,h);
        REQUIRE(view.has_value());
        auto sprite=square();
        const int x=w/2,y=h/2;
        renderer.draw_planar_sprite(texture,sprite,*view);
        pixel(x-6,y-6,0,255,0,1); pixel(x+6,y-6,255,0,0,1);
        pixel(x-6,y+6,255,255,255,1); pixel(x+6,y+6,0,0,255,1);
        clear();
        sprite.flip=SpriteFlip::Vertical;
        renderer.draw_planar_sprite(texture,sprite,*view);
        pixel(x-6,y-6,255,255,255,1); pixel(x+6,y+6,255,0,0,1);
        clear();
        sprite.flip=SpriteFlip::Both;
        renderer.draw_planar_sprite(texture,sprite,*view);
        pixel(x-6,y-6,0,0,255,1); pixel(x+6,y+6,0,255,0,1);
    }

    template<class Pixel,class Clear>
    // Renders sprites partly outside the logical viewport and checks clipped pixels at canvas edges without
    // relying on backend default clipping.
    void canvas_edge(IRenderer& renderer,ITexture* texture,int w,int h,Pixel pixel,Clear clear) {
        auto view=centered(w,h);
        auto sprite=square();
        // Center at x=4: part of the left half lies outside the canvas.
        view.logical_offset.x=4;
        renderer.draw_planar_sprite(texture,sprite,view);
        pixel(1,h/2-6,255,0,0,1);
        pixel(10,h/2-6,0,255,0,1);
        pixel(20,h/2,0,0,0,0);
        clear();
        view.logical_offset.x=-20;
        renderer.draw_planar_sprite(texture,sprite,view);
        pixel(0,h/2,0,0,0,0);
        pixel(w/2,h/2,0,0,0,0);
    }
}
