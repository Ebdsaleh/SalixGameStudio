// Salix/rendering/IRenderTargetProvider.h
#pragma once
#include <Salix/core/Core.h>
#include <cstdint>

namespace Salix {
    // Optional offscreen rendering capability, independent of 2D/3D.
    // The existing framebuffer IDs, GUI texture representation and binding
    // values are retained for compatibility; they are not portable resources.
    class SALIX_API IRenderTargetProvider {
    public:
        virtual ~IRenderTargetProvider() = default;
        virtual uint32_t create_framebuffer(int width, int height) = 0;
        virtual uint64_t get_framebuffer_texture_id(uint32_t framebuffer_id) = 0;
        virtual void bind_framebuffer(uint32_t framebuffer_id) = 0;
        virtual void unbind_framebuffer() = 0;
        virtual int get_current_framebuffer_binding() const = 0;
        virtual void delete_framebuffer(uint32_t framebuffer_id) = 0;
        virtual void restore_framebuffer_binding(int binding) = 0;
        virtual void begin_render_pass(uint32_t framebuffer_id) = 0;
        virtual void end_render_pass() = 0;
    };
}
