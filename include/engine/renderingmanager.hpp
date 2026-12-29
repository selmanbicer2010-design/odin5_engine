#pragma once
#include "core/utilities.hpp"
#include "engine/runtimemanager.hpp"
#include "platform/canvas.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/window/windowapi.hpp"

namespace odin5{
namespace engine{
    class rendering_manager {
    private:
        struct canvas_rendering_context {
            odin5::platform::canvas& canvas;
            odin5::math::spatial::camera_3d camera{};
            odin5::platform::graphics::draw_3d_submit_info_t draw_3d_submit_info{};
        };
        odin5::platform::window::active_window_api& wn_api;
        odin5::platform::graphics::active_graphics_api& gp_api;
        odin5::engine::runtime_manager& rt_manager;
        struct rendering_context_key_t : odin5::util::type_safe_int32_wrapper<rendering_context_key_t> { using type_safe_int32_wrapper::type_safe_int32_wrapper; };
        odin5::util::sequential_unordered_map<canvas_rendering_context, rendering_context_key_t> contexts{};

    public:

        // struct renderable_canvas {
        //     rendering_context_key_t key;
        //     rendering_manager* rm_p;

        // };

        rendering_context_key_t insert_canvas(odin5::platform::canvas& cv);
        canvas_rendering_context* canvas_context_at(rendering_context_key_t key);

        rendering_manager(odin5::platform::window::active_window_api& wn_api, odin5::platform::graphics::active_graphics_api& gp_api, odin5::engine::runtime_manager& rt_manager);
        ~rendering_manager();
    };

}
}
