#pragma once

#include "core/event.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include "platform/window/iwindowapi.hpp"
#include "platform/window/windowapi.hpp"

namespace odin5{
namespace platform{
    class render_window {
    public:
        odin5::platform::window::window_create_info wci;
        static constexpr int32_t invalid_api_key = -10;
        odin5::platform::window::active_window_api* wn_api;
        odin5::platform::graphics::active_graphics_api* gp_api;
        odin5::platform::window::window_key_t wn_key{invalid_api_key};
        odin5::platform::graphics::surface_key_t sf_key{invalid_api_key};
        odin5::event::basic_event<> on_destroy;
        render_window(odin5::platform::window::active_window_api& wn_api, odin5::platform::graphics::active_graphics_api& gp_api, odin5::platform::window::window_create_info wci) {
            this->wci = wci;
            this->wn_api = &wn_api;
            this->gp_api = &gp_api;
            wn_key = wn_api.create_window(wci);
            sf_key = gp_api.create_surface(wn_key);
        }
        render_window(const render_window& other) {
            wn_api = other.wn_api;
            gp_api = other.gp_api;
            wn_key = wn_api->create_window(other.wci);
            sf_key = gp_api->create_surface(wn_key);
        }
        render_window(render_window&& other) {
            wci = std::move(other.wci);
            wn_api = other.wn_api;
            gp_api = other.gp_api;
            wn_key = other.wn_key;
            sf_key = other.sf_key;
            other.wn_key = invalid_api_key;
            other.sf_key = invalid_api_key;
        }
        void destroy() {
            if (wn_key != invalid_api_key and sf_key != invalid_api_key) {
                on_destroy.fire();
                gp_api->destroy_surface(sf_key);
                wn_api->destroy_window(wn_key);
                wn_key = invalid_api_key;
                sf_key = invalid_api_key;
            }
        }
        ~render_window() {
            destroy();
        }

    };

}
}
