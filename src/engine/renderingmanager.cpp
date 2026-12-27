#include "engine/renderingmanager.hpp"

odin5::engine::rendering_manager::rendering_manager::rendering_manager(odin5::platform::window::active_window_api& wn_api, odin5::platform::graphics::active_graphics_api& gp_api, odin5::engine::runtime_manager& rt_manager) : wn_api(wn_api), gp_api(gp_api), rt_manager(rt_manager) {

}

odin5::engine::rendering_manager::~rendering_manager() {

}

odin5::engine::rendering_manager::rendering_context_key_t odin5::engine::rendering_manager::insert_canvas(odin5::platform::canvas& cv) {
    canvas_rendering_context crc { .canvas = cv };
    rendering_context_key_t context_key = contexts.push(crc);
    auto& context = contexts[context_key];

    auto framebuffer_resize_callback_id = wn_api.framebuffer_resize.do_and_connect(context.canvas.wn_key, wn_api.get_framebuffer_size(context.canvas.wn_key), [this, context_key](auto key, glm::ivec2 framebuffer_size){
        auto* context_p = contexts.find(context_key);
        if (!context_p) return;
        auto& context = *context_p;
        if (key == context.canvas.wn_key) {
            context.camera.aspect = wn_api.get_framebuffer_aspect_ratio(context.canvas.wn_key);
            gp_api.set_viewport_and_scissor(context.canvas.sf_key, glm::vec4{0.f, 0.f, framebuffer_size});
            gp_api.framebuffer_resized(context.canvas.sf_key);
        };
    });

    auto render_step_callback_id = rt_manager.render_step.connect([this, context_key]{
        auto* context_p = contexts.find(context_key);
        if (!context_p) return;
        auto& context = *context_p;
        gp_api.set_proj_3d(context.canvas.sf_key, context.camera.proj());
        gp_api.set_view_3d(context.canvas.sf_key, context.camera.view());
        gp_api.draw(context.canvas.sf_key, context.draw_3d_submit_info);
    });


    context.canvas.on_destroy.once([this, context_key, framebuffer_resize_callback_id, render_step_callback_id]{
        wn_api.framebuffer_resize.disconnect(framebuffer_resize_callback_id);
        rt_manager.render_step.disconnect(render_step_callback_id);
        contexts.erase(context_key);
    });

    return context_key;
}

odin5::engine::rendering_manager::canvas_rendering_context* odin5::engine::rendering_manager::canvas_context_at(rendering_context_key_t key) {
    return contexts.find(key);
}
