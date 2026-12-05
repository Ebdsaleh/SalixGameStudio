// Salix/rendering/sdl/SDLRenderer.cpp
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/rendering/sdl/SDLTexture.h>
#include <SDL_image.h>
#include <Salix/window/sdl/SDLWindow.h>
#include <imgui/imgui.h>
#include <iostream>
#include <SDL.h>
#include <algorithm>
#include <cmath>


namespace Salix {

    #ifdef SALIX_TESTS_ENABLED
    static bool G_FORCE_RENDERER_CREATION_FAILURE_FOR_TESTING = false;
    #endif

    struct SDLRenderer::Pimpl {
        // The Renderer's own SDL_Renderer object
        SDL_Renderer* sdl_renderer = nullptr;
        std::unique_ptr<IWindow> window = nullptr;  // The renderer now has full, exclusive ownership of an IWindow object.
        SDL_Window* sdl_window = nullptr;
        SDL_GLContext sdl_gl_context = nullptr;
        Color clear_color = Color::from_rgba_int(15, 20, 40, 255);
        float pixels_per_unit = 100.0f;
        bool reported_nonplanar_sprite = false;
        bool reported_geometry_failure = false;
        bool planar_window_coordinates = false;
        int legacy_logical_width=0, legacy_logical_height=0;
        SDL_Rect legacy_raw_viewport{};
        bool planar_resize_received=false;
    };

    SDLRenderer::SDLRenderer() : pimpl(std::make_unique<Pimpl>()) {}

    SDLRenderer::~SDLRenderer() {
        // The unique_ptr will automatically be destroyed here, but we'll still call shutdown as a safeguard.
       shutdown();
    }

    bool SDLRenderer::initialize(const WindowConfig& config) {
        // 1. Create and take ownership of a new SDLWindow object.
        pimpl->window = std::make_unique<SDLWindow>();

        // 2. Initialize it. If this fails, we don't need to manually delete it.
        // The function will exit, and the unique_ptr will be cleared automatically.
        if (!pimpl->window->initialize(config)) {
            std:: cout << "SDLRenderer::initialize - Window initialization failed!" << std::endl;
            pimpl->window.reset();  // Explicitly clear the pointer.
            return false;
        }

        // 3. Get the native handle and keep the concrete SDL window pointer
        // alongside the owning IWindow wrapper for native backend access.
        void* native_handle = pimpl->window->get_native_handle();
        pimpl->sdl_window = static_cast<SDL_Window*>(native_handle);
        #ifdef SALIX_TESTS_ENABLED
        if (G_FORCE_RENDERER_CREATION_FAILURE_FOR_TESTING) {
            pimpl->sdl_renderer = nullptr;
        } else
        #endif
        {
            pimpl->sdl_renderer = SDL_CreateRenderer(pimpl->sdl_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        }

        if (pimpl->sdl_renderer == nullptr) {
            std::cout << "Renderer::initalize - SDL_CreateRenderer Failed!" << std::endl;
            pimpl->sdl_window = nullptr;
            pimpl->window.reset();  // Cleanup the window object.
            return false;
        }

        std::cout << "Renderer created successfully." << std::endl;
        return true;
    }

    IWindow* SDLRenderer::get_window() {
    // .get() returns the raw pointer so other parts of the engine can use it,
    // but the unique_ptr still retains ownership
    return pimpl->window.get();
    }

    void* SDLRenderer::get_native_handle(){
        return static_cast <void *> (pimpl->sdl_renderer);
    }

    
    SDL_Renderer* SDLRenderer::get_sdl_renderer() {
        return pimpl->sdl_renderer;
    }

    #ifdef SALIX_TESTS_ENABLED
    void SDLRenderer::set_force_renderer_creation_failure_for_testing(bool enabled) {
        G_FORCE_RENDERER_CREATION_FAILURE_FOR_TESTING = enabled;
    }
    #endif

    void SDLRenderer::shutdown() {
        std::cout << "Shutting down renderer." << std::endl;
        if (pimpl->sdl_renderer) {
            SDL_DestroyRenderer(pimpl->sdl_renderer);
        }

        pimpl->planar_window_coordinates = false;
        pimpl->sdl_renderer = nullptr; // Prevent double-deletion
        pimpl->sdl_window = nullptr;
        pimpl->window = nullptr;
    }

    void SDLRenderer::clear() {
        SDL_SetRenderDrawColor(pimpl->sdl_renderer, 0, 0, 0, 255);
        SDL_RenderClear(pimpl->sdl_renderer);
    }

    void SDLRenderer::begin_frame() {
        // Set the draw color and clear the screen
        SDL_SetRenderDrawColor(pimpl->sdl_renderer, 15, 20, 40, 255); // A dark-blue color.
        SDL_RenderClear(pimpl->sdl_renderer);
    }

    void SDLRenderer::end_frame() {
        // Present the back buffer to the screen.
        SDL_RenderPresent(pimpl->sdl_renderer);
    }

    // Texture loading implementation.
    ITexture* SDLRenderer::load_texture(const char* file_path) {
        SDL_Texture* texture = IMG_LoadTexture(pimpl->sdl_renderer, file_path);

        if (texture == nullptr) {
            std::cerr << "SDLRenderer::load_texture - Failed to load texture " << file_path << "! SDL_image Error: " << IMG_GetError()<< std::endl;
            return nullptr;
        }
        return new SDLTexture(texture);
    }

    Color SDLRenderer::get_clear_color() const {
        return pimpl->clear_color;
    }
    void SDLRenderer::draw_texture(ITexture* texture, const Rect& dest_rect) {
        if (!pimpl->sdl_renderer || !texture) return;

        // A texture from another graphics backend is not an SDLTexture.
        auto* sdl_texture = dynamic_cast<SDLTexture*>(texture);
        if (!sdl_texture) return;
        SDL_Texture* raw_texture = sdl_texture->get_raw_texture();
        if (!raw_texture) return;

        SDL_Rect destination = { dest_rect.x, dest_rect.y, dest_rect.w, dest_rect.h };
        SDL_RenderCopy(pimpl->sdl_renderer, raw_texture, nullptr, &destination);
    }
    void SDLRenderer::set_pixels_per_unit(float ppu) {
        // Invalid density cannot define a meaningful world-to-pixel conversion.
        if (std::isfinite(ppu) && ppu > 0.0f) {
            pimpl->pixels_per_unit = ppu;
        }
    }

    float SDLRenderer::get_pixels_per_unit() const {
        return pimpl->pixels_per_unit;
    }

    void SDLRenderer::draw_sprite(ITexture* texture, const Transform* transform, const Color& color, SpriteFlip flip) {
        if (!pimpl->sdl_renderer || !texture || !transform) return;
        auto* sdl_texture = dynamic_cast<SDLTexture*>(texture);
        if (!sdl_texture) return;
        SDL_Texture* raw = sdl_texture->get_raw_texture();
        if (!raw || texture->get_width() <= 0 || texture->get_height() <= 0) return;
        if (!std::isfinite(color.r) || !std::isfinite(color.g) ||
            !std::isfinite(color.b) || !std::isfinite(color.a)) return;

        // Initial planar view: centered origin, +Y up, one logical pixel per
        // asset pixel at unit scale. A game camera/presentation policy follows
        // separately; this is not a perspective projection.
        SDL_Rect viewport{};
        SDL_RenderGetViewport(pimpl->sdl_renderer, &viewport);
        if (viewport.w <= 0 || viewport.h <= 0) return;
        const float ppu = pimpl->pixels_per_unit;
        const glm::mat4 model = transform->get_model_matrix();
        for (int column = 0; column < 4; ++column) {
            for (int row = 0; row < 4; ++row) {
                if (!std::isfinite(model[column][row])) return;
            }
        }
        // Only XY-plane affine sprites are supported by this backend.
        // Constant Z translation does not affect their 2D placement.
        if (std::abs(model[0].z) > 1.0e-5f || std::abs(model[1].z) > 1.0e-5f) {
            if (!pimpl->reported_nonplanar_sprite) {
                std::cerr << "SDLRenderer: nonplanar sprite requires spatial rendering.\n";
                pimpl->reported_nonplanar_sprite = true;
            }
            return;
        }
        const float half_w = 0.5f * static_cast<float>(texture->get_width()) / ppu;
        const float half_h = 0.5f * static_cast<float>(texture->get_height()) / ppu;
        const glm::vec2 corners[4] = {
            {-half_w, half_h}, {half_w, half_h},
            {half_w, -half_h}, {-half_w, -half_h}
        };
        const SDL_FPoint uv[4] = {{0,0}, {1,0}, {1,1}, {0,1}};
        const auto channel = [](float v) {
            return static_cast<Uint8>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
        };
        const SDL_Color tint{channel(color.r), channel(color.g), channel(color.b), channel(color.a)};
        SDL_Vertex vertices[4]{};
        for (int i = 0; i < 4; ++i) {
            const glm::vec4 world = model * glm::vec4(corners[i], 0.0f, 1.0f);
            const float x = 0.5f * viewport.w + world.x * ppu;
            const float y = 0.5f * viewport.h - world.y * ppu;
            if (!std::isfinite(x) || !std::isfinite(y)) return;
            vertices[i].position = {x, y};
            vertices[i].color = tint;
            vertices[i].tex_coord = uv[i];
            if (flip == SpriteFlip::Horizontal || flip == SpriteFlip::Both)
                vertices[i].tex_coord.x = 1.0f - uv[i].x;
            if (flip == SpriteFlip::Vertical || flip == SpriteFlip::Both)
                vertices[i].tex_coord.y = 1.0f - uv[i].y;
        }
        // SDL geometry uses per-vertex modulation. Preserve the texture's
        // blend mode so a sprite draw does not alter later texture draws.
        SDL_BlendMode previous_blend;
        if (SDL_GetTextureBlendMode(raw, &previous_blend) != 0) return;
        if (SDL_SetTextureBlendMode(raw, SDL_BLENDMODE_BLEND) != 0) return;
        const int indices[6] = {0, 1, 2, 0, 2, 3};
        const int result = SDL_RenderGeometry(pimpl->sdl_renderer, raw, vertices, 4, indices, 6);
        SDL_SetTextureBlendMode(raw, previous_blend);
        if (result != 0 && !pimpl->reported_geometry_failure) {
            std::cerr << "SDLRenderer: sprite geometry draw failed: " << SDL_GetError() << '\n';
            pimpl->reported_geometry_failure = true;
        }
    }
          

    void SDLRenderer::draw_planar_sprite(ITexture* texture, const PlanarSprite& sprite,
                                         const PlanarRenderView& view) {
        if (!pimpl->sdl_renderer || !texture) return;
        auto* typed = dynamic_cast<SDLTexture*>(texture);
        if (!typed || !typed->get_raw_texture() ||
            texture->get_width() <= 0 || texture->get_height() <= 0) return;
        const auto q = planar_detail::prepare(sprite,view);
        if (!q) return;
        auto* renderer = pimpl->sdl_renderer;
        SDL_Rect viewport{};
        SDL_RenderGetViewport(renderer,&viewport);
        float sx=0,sy=0;
        SDL_RenderGetScale(renderer,&sx,&sy);
        // Direct matched-region operation only; pass-level Fit/DPI
        // integration will reconcile SDL logical scaling separately.
        if (sx != 1.0f || sy != 1.0f ||
            viewport.w != view.logical_extent.x || viewport.h != view.logical_extent.y)
            return;

        const auto channel=[](float x) { return static_cast<Uint8>(std::lround(x*255.0f)); };
        const SDL_Color tint{channel(q->tint.r),channel(q->tint.g),
                             channel(q->tint.b),channel(q->tint.a)};
        const SDL_FPoint uv[4]={{0,0},{1,0},{1,1},{0,1}};
        SDL_Vertex vertices[4]{};
        for (int i=0;i<4;++i) {
            vertices[i].position={static_cast<float>(q->corners[i].x),
                                  static_cast<float>(q->corners[i].y)};
            vertices[i].color=tint;
            vertices[i].tex_coord={q->flip_x ? 1.0f-uv[i].x : uv[i].x,
                                   q->flip_y ? 1.0f-uv[i].y : uv[i].y};
        }

        auto* raw=typed->get_raw_texture();
        SDL_BlendMode previous;
        Uint8 old_r=0,old_g=0,old_b=0,old_alpha=0;
        // Geometry uses vertex tint, not texture modulation. Some SDL2
        // paths modify the texture's modulation while submitting geometry.
        // Preserve the caller's RenderCopy settings as well as blend mode.
        if (SDL_GetTextureBlendMode(raw,&previous)!=0 ||
            SDL_GetTextureColorMod(raw,&old_r,&old_g,&old_b)!=0 ||
            SDL_GetTextureAlphaMod(raw,&old_alpha)!=0 ||
            SDL_SetTextureBlendMode(raw,SDL_BLENDMODE_BLEND)!=0) return;
        const int indices[6]={0,1,2,0,2,3};
        const int result=SDL_RenderGeometry(renderer,raw,vertices,4,indices,6);
        // Attempt every restoration even when submission or another
        // restoration fails. Setters do not affect already queued draws.
        const int color_result=SDL_SetTextureColorMod(raw,old_r,old_g,old_b);
        const int alpha_result=SDL_SetTextureAlphaMod(raw,old_alpha);
        const int blend_result=SDL_SetTextureBlendMode(raw,previous);
        if ((color_result!=0 || alpha_result!=0 || blend_result!=0) &&
            !pimpl->reported_geometry_failure) {
            std::cerr << "SDLRenderer: planar texture state restoration failed: " << SDL_GetError() << '\n';
            pimpl->reported_geometry_failure=true;
        }
        if (result!=0 && !pimpl->reported_geometry_failure) {
            std::cerr << "SDLRenderer: planar sprite draw failed: " << SDL_GetError() << '\n';
            pimpl->reported_geometry_failure=true;
        }
    }

    void SDLRenderer::set_viewport(int x, int y, int width, int height) {
        auto* renderer=pimpl->sdl_renderer;
        if (!renderer || x<0 || y<0 || width<=0 || height<=0) return;
        // Native Fit callers establish unit scale before setting a
        // drawable rectangle. Do not silently reset SDL logical size,
        // scale, clip or render target (legacy resize behavior is separate).
        float sx=0,sy=0;
        SDL_RenderGetScale(renderer,&sx,&sy);
        if (sx!=1.0f || sy!=1.0f) return;
        int dw=0,dh=0;
        if (SDL_GetRendererOutputSize(renderer,&dw,&dh)!=0 ||
            x>dw || y>dh || width>dw-x || height>dh-y) return;
        const SDL_Rect region{x,y,width,height};
        if (SDL_RenderSetViewport(renderer,&region)!=0)
            std::cerr << "SDLRenderer: viewport setup failed: " << SDL_GetError() << '\n';
    }

    bool SDLRenderer::enable_planar_window_coordinates() {
        auto* native=pimpl->sdl_renderer;
        if (!native || !pimpl->sdl_window || SDL_GetRenderTarget(native) ||
            pimpl->planar_window_coordinates || SDL_RenderIsClipEnabled(native)) return false;
        int w=0,h=0,lw=0,lh=0;
        float sx=0,sy=0;
        SDL_RenderGetLogicalSize(native,&lw,&lh);
        SDL_RenderGetScale(native,&sx,&sy);
        if (SDL_GetRendererOutputSize(native,&w,&h)!=0 || w<=0 || h<=0 ||
            (lw==0 && lh==0 && (sx!=1 || sy!=1)) ||
            (lw==0)!=(lh==0)) return false;
        // Logical mode is the normal SDL-managed Fit state. For an
        // unscaled raw window preserve its viewport if no resize occurs.
        SDL_RenderGetViewport(native,&pimpl->legacy_raw_viewport);
        pimpl->legacy_logical_width=lw;
        pimpl->legacy_logical_height=lh;
        pimpl->planar_resize_received=false;
        pimpl->planar_window_coordinates=true;
        if (SDL_RenderSetLogicalSize(native,0,0)!=0 ||
            SDL_RenderSetScale(native,1,1)!=0 ||
            SDL_RenderSetViewport(native,nullptr)!=0 ||
            SDL_RenderSetClipRect(native,nullptr)!=0) {
            if (!disable_planar_window_coordinates())
                std::cerr<<"SDL planar window: setup rollback failed\n";
            return false;
        }
        return true;
    }

    bool SDLRenderer::disable_planar_window_coordinates() {
        auto* native=pimpl->sdl_renderer;
        if (!pimpl->planar_window_coordinates) return true;
        if (!native || SDL_GetRenderTarget(native)) return false;
        const int w=pimpl->legacy_logical_width,h=pimpl->legacy_logical_height;
        // SDL recomputes its logical viewport/scale for current output.
        // Do not reconstruct a scaled viewport from rounded SDL getters.
        if (SDL_RenderSetLogicalSize(native,w,h)!=0) return false;
        if (w==0 && h==0) {
            if (SDL_RenderSetScale(native,1,1)!=0 ||
                SDL_RenderSetViewport(native,pimpl->planar_resize_received?
                    nullptr:&pimpl->legacy_raw_viewport)!=0) return false;
        }
        if (SDL_RenderSetClipRect(native,nullptr)!=0) return false;
        pimpl->planar_window_coordinates=false;
        return true;
    }

    void SDLRenderer::on_window_resize(int width, int height) {
    
        if (pimpl->sdl_renderer && width > 0 && height > 0) {
            if (pimpl->planar_window_coordinates) {
                // Record the policy legacy on_window_resize would apply.
                pimpl->legacy_logical_width=width;
                pimpl->legacy_logical_height=height;
                pimpl->planar_resize_received=true;
                // Resize notification dimensions are window coordinates,
                // not drawable pixels. Let SDL resolve the full native
                // window viewport, never reinstate logical scaling.
                if (!SDL_GetRenderTarget(pimpl->sdl_renderer) &&
                    SDL_RenderSetViewport(pimpl->sdl_renderer,nullptr)!=0)
                    std::cerr<<"SDL planar window resize: viewport setup failed\n";
                return;
            }
            // This function tells SDL to maintain a logical rendering resolution
            // and scale it to the window. It's a great way to handle
            // different resolutions in a 2D renderer.
            SDL_RenderSetLogicalSize(pimpl->sdl_renderer, width, height);

            // You should also update any internal width/height members you have
            // this->window_width = width;
            // this->window_height = height;
        }
    }



    SDL_Window* SDLRenderer::get_sdl_window() const {
        return pimpl->sdl_window;
    }

} // namespace Salix