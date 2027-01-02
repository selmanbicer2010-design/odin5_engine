#pragma once

#include "engine/renderutils.hpp"
#include "engine/runtimemanager.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include "platform/graphics/vulkangraphicsapi.hpp"
#include "platform/window/iwindowapi.hpp"
#include "platform/window/windowapi.hpp"
namespace odin5{
namespace engine{

class engine {
public:
    engine(platform::graphics::graphics_create_info gci = {}) : graphics_api(gci, window_api) {}
    platform::window::active_window_api window_api{};
    platform::graphics::active_graphics_api graphics_api;
    odin5::engine::runtime_manager runtime_manager{window_api};

    [[nodiscard]]
    odin5::engine::render::scene_view create_scene_view(platform::window::window_create_info wci = {}) {
        return odin5::engine::render::scene_view{runtime_manager, {window_api, graphics_api, wci}};
    }

};

}
}
