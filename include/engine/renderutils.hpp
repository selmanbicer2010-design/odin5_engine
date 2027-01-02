#pragma once
#include "core/math/spatial.hpp"
#include "core/model.hpp"
#include "engine/runtimemanager.hpp"
#include "platform/renderwindow.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include <deque>

namespace odin5{
namespace engine{
namespace render{

    struct renderable_mesh {
        platform::graphics::mesh_idx_t mesh_index;
        platform::graphics::image_idx_t image_index;
        glm::vec4 tint;
    };

    struct renderable_model {
        renderable_model(odin5::platform::graphics::active_graphics_api& gp_api, const odin5::mdl::model& model);
        std::vector<renderable_mesh> renderable_meshes;
        math::spatial::transform_3d transform{};

    };

    struct scene_view {
        scene_view(const scene_view&) = delete;
        scene_view& operator=(const scene_view&) = delete;
        scene_view(odin5::engine::runtime_manager& rt_manager, odin5::platform::render_window&& cv);
        odin5::platform::render_window render_window;
        odin5::math::spatial::camera_3d camera{};
        odin5::platform::graphics::draw_3d_submit_info_t draw_3d_submit_info{};
        std::deque<renderable_model> models;
        renderable_model& add_model(const odin5::mdl::model& m);
    };


}
}
}
