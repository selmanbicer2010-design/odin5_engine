#include "engine/renderutils.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include <glm/common.hpp>
#include <unordered_map>

odin5::engine::rendering_canvas::rendering_canvas(odin5::engine::runtime_manager& rt_manager, odin5::platform::canvas&& cv) : canvas(std::move(cv)) {
    auto framebuffer_resize_callback_id = canvas.wn_api->framebuffer_resize.do_and_connect(canvas.wn_key, canvas.wn_api->get_framebuffer_size(canvas.wn_key), [this](auto key, glm::ivec2 framebuffer_size){
        if (key == canvas.wn_key) {
            camera.aspect = canvas.wn_api->get_framebuffer_aspect_ratio(canvas.wn_key);
            canvas.gp_api->set_viewport_and_scissor(canvas.sf_key, glm::vec4{0.f, 0.f, framebuffer_size});
            canvas.gp_api->framebuffer_resized(canvas.sf_key);
        };
    });

    auto render_step_callback_id = rt_manager.render_step.connect([this]{
        canvas.gp_api->set_proj_3d(canvas.sf_key, camera.proj());
        canvas.gp_api->set_view_3d(canvas.sf_key, camera.view());
        canvas.gp_api->draw(canvas.sf_key, draw_3d_submit_info);
    });

    canvas.on_destroy.once([this, &rt_manager, framebuffer_resize_callback_id, render_step_callback_id]{
        canvas.wn_api->framebuffer_resize.disconnect(framebuffer_resize_callback_id);
        rt_manager.render_step.disconnect(render_step_callback_id);
    });
}

odin5::engine::renderable_model::renderable_model(odin5::platform::graphics::active_graphics_api& gp_api, const odin5::mdl::model& model) {
    std::unordered_map<size_t, std::pair<platform::graphics::image_idx_t, glm::vec4>> uploaded_images;
    for (size_t i = 0; i < model.meshes.size(); i++) {
        auto& mesh = model.meshes[i];
        auto& renderable_mesh = renderable_meshes.emplace_back(0, 0, glm::vec4{1.f, 1.f, 1.f, 1.f});
        renderable_mesh.mesh_index = (gp_api.upload_mesh(mesh));
        auto material_index = model.mesh_to_material[i];
        if (auto uploaded = uploaded_images.find(material_index); uploaded != uploaded_images.end()) {
            //has been uploaded
            auto& material = uploaded->second;
            renderable_mesh.image_index = material.first;
            renderable_mesh.tint = material.second;
        }
        else {
            //hasnt been uploaded
            auto& material = model.materials[material_index];
            renderable_mesh.image_index = (gp_api.upload_image(material.image));
            renderable_mesh.tint = material.tint;
            uploaded_images.emplace(material_index, std::pair{renderable_mesh.image_index, renderable_mesh.tint});
        }
    }
}
