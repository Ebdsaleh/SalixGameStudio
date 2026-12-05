// Salix/rendering/PlanarPresentationPass.cpp
#include <Salix/rendering/PlanarPresentationPass.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <iostream>

namespace Salix {
    namespace {
        struct SDLPresentationState {
            SDL_Renderer* native;
            SDL_Rect viewport{},clip{};
            SDL_bool clip_enabled=SDL_FALSE;
            Uint8 r=0,g=0,b=0,a=0;
            bool armed=false;

            explicit SDLPresentationState(SDL_Renderer* renderer):native(renderer) {
                SDL_RenderGetViewport(native,&viewport);
                SDL_RenderGetClipRect(native,&clip);
                clip_enabled=SDL_RenderIsClipEnabled(native);
                armed=SDL_GetRenderDrawColor(native,&r,&g,&b,&a)==0;
            }
            SDLPresentationState(const SDLPresentationState&)=delete;
            SDLPresentationState& operator=(const SDLPresentationState&)=delete;
            bool restore() {
                if (!armed) return true;
                armed=false;
                const int v=SDL_RenderSetViewport(native,&viewport);
                const int c=SDL_RenderSetClipRect(native,clip_enabled?&clip:nullptr);
                const int d=SDL_SetRenderDrawColor(native,r,g,b,a);
                if (v!=0 || c!=0 || d!=0) {
                    std::cerr<<"SDL planar presentation: state restoration failed\n";
                    return false;
                }
                return true;
            }
            ~SDLPresentationState() { restore(); }
        };

        std::optional<PlanarSpritePassResult> present_sdl(
            Realm& realm,SDLRenderer& renderer,const DrawableFitViewport& fit,
            const PlanarRenderView& view) {
            auto* native=renderer.get_sdl_renderer();
            if (!native || SDL_GetRenderTarget(native)) return std::nullopt;
            int dw=0,dh=0,lw=0,lh=0;
            float sx=0,sy=0;
            SDL_RenderGetLogicalSize(native,&lw,&lh);
            SDL_RenderGetScale(native,&sx,&sy);
            // Do not alter SDL logical-size/event-coordinate transforms in
            // this scoped operation. A dedicated planar window lifecycle
            // must establish raw drawable coordinates before calling it.
            if (lw!=0 || lh!=0 || sx!=1 || sy!=1 ||
                SDL_GetRendererOutputSize(native,&dw,&dh)!=0 ||
                glm::ivec2(dw,dh)!=fit.drawable_extent) return std::nullopt;
            SDLPresentationState state(native);
            if (!state.armed) return std::nullopt;
            if (SDL_RenderSetClipRect(native,nullptr)!=0) return std::nullopt;
            renderer.set_viewport(fit.origin.x,fit.origin.y,fit.extent.x,fit.extent.y);
            SDL_Rect actual{};
            SDL_RenderGetViewport(native,&actual);
            if (actual.x!=fit.origin.x || actual.y!=fit.origin.y ||
                actual.w!=fit.extent.x || actual.h!=fit.extent.y) return std::nullopt;
            // SDL_RenderClear ignores the viewport and clip rectangle.
            if (SDL_SetRenderDrawColor(native,0,0,0,255)!=0 ||
                SDL_RenderClear(native)!=0) return std::nullopt;
            auto result=submit_planar_sprites(realm,renderer,view);
            if (!state.restore()) return std::nullopt;
            return result;
        }

        struct GLPresentationState {
            GLfloat viewport[4]{};
            GLboolean mask[4]{};
            GLboolean scissor=GL_FALSE;
            GLPresentationState() {
                glad_glGetFloati_v(GL_VIEWPORT,0,viewport);
                glad_glGetBooleani_v(GL_COLOR_WRITEMASK,0,mask);
                scissor=glad_glIsEnabledi(GL_SCISSOR_TEST,0);
            }
            GLPresentationState(const GLPresentationState&)=delete;
            GLPresentationState& operator=(const GLPresentationState&)=delete;
            ~GLPresentationState() {
                glad_glViewportIndexedf(0,viewport[0],viewport[1],viewport[2],viewport[3]);
                glad_glColorMaski(0,mask[0],mask[1],mask[2],mask[3]);
                if (scissor) glad_glEnablei(GL_SCISSOR_TEST,0);
                else glad_glDisablei(GL_SCISSOR_TEST,0);
            }
        };

        bool gl_target_matches(OpenGLRenderer& renderer,const glm::ivec2& extent) {
            if (!renderer.get_sdl_gl_context() ||
                SDL_GL_GetCurrentContext()!=renderer.get_sdl_gl_context() ||
                SDL_GL_GetCurrentWindow()!=renderer.get_sdl_window()) return false;
            GLint fb=0,buffer=0;
            glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fb);
            glad_glGetIntegerv(GL_DRAW_BUFFER0,&buffer);
            int w=0,h=0;
            if (!fb) {
                if (buffer!=GL_BACK && buffer!=GL_BACK_LEFT &&
                    buffer!=GL_FRONT && buffer!=GL_FRONT_LEFT) return false;
                SDL_GL_GetDrawableSize(renderer.get_sdl_window(),&w,&h);
            } else {
                if (buffer!=GL_COLOR_ATTACHMENT0 ||
                    glad_glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
                    return false;
                GLint kind=0,name=0,level=0;
                glad_glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
                    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&kind);
                if (kind!=GL_TEXTURE) return false;
                glad_glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
                    GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
                glad_glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
                    GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
                if (!name || !glad_glIsTexture(static_cast<GLuint>(name))) return false;
                glad_glGetTextureLevelParameteriv(static_cast<GLuint>(name),level,GL_TEXTURE_WIDTH,&w);
                glad_glGetTextureLevelParameteriv(static_cast<GLuint>(name),level,GL_TEXTURE_HEIGHT,&h);
            }
            return glm::ivec2(w,h)==extent;
        }

        std::optional<PlanarSpritePassResult> present_gl(
            Realm& realm,OpenGLRenderer& renderer,const DrawableFitViewport& fit,
            const PlanarRenderView& view) {
            if (!gl_target_matches(renderer,fit.drawable_extent)) return std::nullopt;
            GLint maximum[2]{};
            glad_glGetIntegerv(GL_MAX_VIEWPORT_DIMS,maximum);
            if (fit.extent.x>maximum[0] || fit.extent.y>maximum[1]) return std::nullopt;
            // The pass owns color output only. Reject incompatible global
            // stencil/logic/discard state rather than silently changing it.
            if (glad_glIsEnabled(GL_STENCIL_TEST) || glad_glIsEnabled(GL_COLOR_LOGIC_OP) ||
                glad_glIsEnabled(GL_RASTERIZER_DISCARD)) return std::nullopt;
            GLPresentationState state;
            const auto origin=drawable_fit_gl_origin(fit);
            glad_glViewportIndexedf(0,static_cast<GLfloat>(origin.x),static_cast<GLfloat>(origin.y),
                static_cast<GLfloat>(fit.extent.x),static_cast<GLfloat>(fit.extent.y));
            GLint actual[4]{};
            glad_glGetIntegerv(GL_VIEWPORT,actual);
            if (actual[0]!=origin.x || actual[1]!=origin.y ||
                actual[2]!=fit.extent.x || actual[3]!=fit.extent.y) return std::nullopt;
            glad_glDisablei(GL_SCISSOR_TEST,0);
            glad_glColorMaski(0,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            // Clear draw buffer zero, including bars, without changing
            // GL_COLOR_CLEAR_VALUE or touching depth/stencil contents.
            const GLfloat black[4]{0,0,0,1};
            glad_glClearBufferfv(GL_COLOR,0,black);
            return submit_planar_sprites(realm,renderer,view);
        }
    }

    std::optional<PlanarSpritePassResult> present_planar_sprites(
        Realm& realm,IRenderer& renderer,const DrawableFitViewport& fit,
        const PlanarRenderView& logical_view) {
        const auto canonical=make_drawable_fit_viewport(fit.logical_extent.x,fit.logical_extent.y,
            fit.drawable_extent.x,fit.drawable_extent.y);
        if (!canonical || canonical->origin!=fit.origin || canonical->extent!=fit.extent)
            return std::nullopt;
        auto view=make_drawable_planar_view(fit,logical_view);
        const double ppu=renderer.get_pixels_per_unit();
        if (!view || !std::isfinite(ppu) || ppu<=0 ||
            !planar_detail::representable(view->logical_offset.x) ||
            !planar_detail::representable(view->logical_offset.y)) return std::nullopt;
        // Backend dispatch is confined to this Engine translation unit.
        // No additional renderer interface or gameplay-facing native API.
        if (auto* sdl=dynamic_cast<SDLRenderer*>(&renderer))
            return present_sdl(realm,*sdl,fit,*view);
        if (auto* gl=dynamic_cast<OpenGLRenderer*>(&renderer))
            return present_gl(realm,*gl,fit,*view);
        return std::nullopt;
    }

    bool prepare_planar_window(IRenderer& renderer) {
        if (auto* sdl=dynamic_cast<SDLRenderer*>(&renderer))
            return sdl->enable_planar_window_coordinates();
        if (auto* gl=dynamic_cast<OpenGLRenderer*>(&renderer)) {
            if (!gl->get_sdl_gl_context() ||
                SDL_GL_GetCurrentContext()!=gl->get_sdl_gl_context() ||
                SDL_GL_GetCurrentWindow()!=gl->get_sdl_window()) return false;
            GLint target=0;
            glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);
            return target==0;
        }
        return false;
    }

    std::unique_ptr<PlanarWindowSession> PlanarWindowSession::begin(IRenderer& renderer,float ppu) {
        const float previous=renderer.get_pixels_per_unit();
        if (!std::isfinite(ppu) || ppu<=0 ||
            !std::isfinite(previous) || previous<=0) return nullptr;
        auto session=std::unique_ptr<PlanarWindowSession>(new PlanarWindowSession(renderer,previous));
        if (!prepare_planar_window(renderer)) return nullptr;
        session->acquired_=true;
        renderer.set_pixels_per_unit(ppu);
        if (renderer.get_pixels_per_unit()!=ppu) return nullptr;
        return session;
    }

    bool PlanarWindowSession::close() {
        if (!acquired_) return true;
        if (auto* sdl=dynamic_cast<SDLRenderer*>(renderer_)) {
            if (!sdl->disable_planar_window_coordinates()) return false;
        }
        renderer_->set_pixels_per_unit(previous_ppu_);
        if (renderer_->get_pixels_per_unit()!=previous_ppu_) return false;
        acquired_=false;
        return true;
    }

    PlanarWindowSession::~PlanarWindowSession() {
        if (!close())
            std::cerr<<"Planar window session: legacy renderer restoration failed\n";
    }

    std::optional<PlanarWindowSnapshot> measure_planar_window(
        IRenderer& renderer,int logical_width,int logical_height) {
        SDL_Window* window=nullptr;
        int dw=0,dh=0;
        if (auto* sdl=dynamic_cast<SDLRenderer*>(&renderer)) {
            auto* native=sdl->get_sdl_renderer();
            window=sdl->get_sdl_window();
            if (!native || !window || SDL_GetRenderTarget(native)) return std::nullopt;
            int lw=0,lh=0;
            float sx=0,sy=0;
            SDL_RenderGetLogicalSize(native,&lw,&lh);
            SDL_RenderGetScale(native,&sx,&sy);
            if (lw!=0 || lh!=0 || sx!=1 || sy!=1 ||
                SDL_GetRendererOutputSize(native,&dw,&dh)!=0) return std::nullopt;
        } else if (auto* gl=dynamic_cast<OpenGLRenderer*>(&renderer)) {
            window=gl->get_sdl_window();
            if (!window || !gl->get_sdl_gl_context() ||
                SDL_GL_GetCurrentContext()!=gl->get_sdl_gl_context() ||
                SDL_GL_GetCurrentWindow()!=window) return std::nullopt;
            GLint target=0;
            glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&target);
            if (target!=0) return std::nullopt;
            SDL_GL_GetDrawableSize(window,&dw,&dh);
        } else return std::nullopt;
        int ww=0,wh=0;
        SDL_GetWindowSize(window,&ww,&wh);
        if (ww<=0 || wh<=0 || (SDL_GetWindowFlags(window)&SDL_WINDOW_MINIMIZED))
            return std::nullopt;
        auto fit=make_drawable_fit_viewport(logical_width,logical_height,dw,dh);
        if (!fit) return std::nullopt;
        return PlanarWindowSnapshot{{ww,wh},*fit};
    }
}
