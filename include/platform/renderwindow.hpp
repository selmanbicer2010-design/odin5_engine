#pragma once

#include "core/event.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include "platform/window/iwindowapi.hpp"
#include "platform/window/windowapi.hpp"
#include "platform/window/windowapienum.hpp"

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

        odin5::event::basic_event<glm::ivec2> window_move, window_resize, framebuffer_resize;
        odin5::event::basic_event<> window_close, window_refresh;
        odin5::event::basic_event<window::enm::enum_t> window_focus, window_iconify, window_maximize, cursor_enter;
        odin5::event::basic_event<glm::vec2> window_content_scale, cursor_move, cursor_scroll;
        odin5::event::basic_event<window::enm::input::key_t, window::enm::input::action_t, window::enm::input::mods_t> key;
        odin5::event::basic_event<uint32_t> character;
        odin5::event::basic_event<window::enm::input::mouse_button_t, window::enm::input::action_t, window::enm::input::mods_t> mouse_button;


        render_window(odin5::platform::window::active_window_api& wn_api, odin5::platform::graphics::active_graphics_api& gp_api, odin5::platform::window::window_create_info wci) {
            this->wci = wci;
            this->wn_api = &wn_api;
            this->gp_api = &gp_api;
            wn_key = wn_api.create_window(wci);
            sf_key = gp_api.create_surface(wn_key);
            connect_events();
        }
        render_window(const render_window& other) {
            wci = other.wci;
            wn_api = other.wn_api;
            gp_api = other.gp_api;
            wn_key = wn_api->create_window(wci);
            sf_key = gp_api->create_surface(wn_key);
            connect_events();
        }
        render_window(render_window&& other) {
            wci = std::move(other.wci);
            wn_api = other.wn_api;
            gp_api = other.gp_api;
            wn_key = other.wn_key;
            sf_key = other.sf_key;
            other.wn_key = invalid_api_key;
            other.sf_key = invalid_api_key;
            other.disconnect_events();
            connect_events();
        }
        void destroy() {
            if (wn_key != invalid_api_key and sf_key != invalid_api_key) {
                disconnect_events();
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

        // window methods
        bool should_close() { return wn_api->should_close(wn_key); }
        glm::ivec2 get_framebuffer_size() { return wn_api->get_framebuffer_size(wn_key); }
        float get_framebuffer_aspect_ratio() { return wn_api->get_framebuffer_aspect_ratio(wn_key); }
        glm::ivec2 get_window_size() { return wn_api->get_window_size(wn_key); }
        glm::ivec2 get_window_position() { return wn_api->get_window_position(wn_key); }
        window::enm::fullscreen_mode_t get_fullscreen_mode() { return wn_api->get_fullscreen_mode(wn_key); }
        void set_window_size(glm::ivec2 size) { wn_api->set_window_size(wn_key, size); }
        void set_window_position(glm::ivec2 position) { wn_api->set_window_position(wn_key, position); }
        void set_fullscreen_mode(window::enm::fullscreen_mode_t state) { wn_api->set_fullscreen_mode(wn_key, state); }
        void set_decorated(bool state) { wn_api->set_decorated(wn_key, state); }
        void set_decoration_preference(bool state) { wn_api->set_decoration_preference(wn_key, state); }
        void set_window_icon(std::string_view path) { wn_api->set_window_icon(wn_key, path); }
        window::enm::input::action_t key_state(window::enm::input::key_t k) { return wn_api->key_state(wn_key, k); }
        window::enm::input::action_t mouse_state(window::enm::input::mouse_button_t button) { return wn_api->mouse_state(wn_key, button); }
        glm::vec2 get_mouse_position() { return wn_api->get_mouse_position(wn_key); }
        //non native
        void toggle_fullscreen() {
            get_fullscreen_mode() == window::enm::fullscreen_modes::free ? set_fullscreen_mode(window::enm::fullscreen_modes::exclusive) : set_fullscreen_mode(window::enm::fullscreen_modes::free);
        }

        // graphics methods
        void set_viewport(glm::vec4 vp) { gp_api->set_viewport(sf_key, vp); }
        void set_scissor(glm::vec4 sc) { gp_api->set_scissor(sf_key, sc); }
        void set_viewport_and_scissor(glm::vec4 vp) { gp_api->set_viewport_and_scissor(sf_key, vp); }
        void set_view_3d(const glm::mat4& view) { gp_api->set_view_3d(sf_key, view); }
        void set_proj_3d(const glm::mat4& proj) { gp_api->set_proj_3d(sf_key, proj); }
        void set_clear_color(glm::vec4 clear) { gp_api->set_clear_color(sf_key, clear); }
        void draw(graphics::draw_3d_submit_info_constref_t info) { gp_api->draw(sf_key, info); }
        void framebuffer_resized() { gp_api->framebuffer_resized(sf_key); }

    private:
        std::vector<std::function<void()>> disconnectors;

        template <typename... args_t>
        void forward(odin5::event::basic_event<window::window_key_t, args_t...>& from, odin5::event::basic_event<args_t...>& to) {
            auto c = from.connect([this, &to](const window::window_key_t& source, const args_t&... args) {
                if (source == wn_key) to.fire(args...);
            });
            disconnectors.push_back([&from, c] { from.disconnect(c); });
        }

        void connect_events() {
            forward(wn_api->window_move, window_move);
            forward(wn_api->window_resize, window_resize);
            forward(wn_api->framebuffer_resize, framebuffer_resize);
            forward(wn_api->window_close, window_close);
            forward(wn_api->window_refresh, window_refresh);
            forward(wn_api->window_focus, window_focus);
            forward(wn_api->window_iconify, window_iconify);
            forward(wn_api->window_maximize, window_maximize);
            forward(wn_api->window_content_scale, window_content_scale);
            forward(wn_api->cursor_enter, cursor_enter);
            forward(wn_api->cursor_move, cursor_move);
            forward(wn_api->cursor_scroll, cursor_scroll);
            forward(wn_api->key, key);
            forward(wn_api->character, character);
            forward(wn_api->mouse_button, mouse_button);
        }

        void disconnect_events() {
            for (auto& d : disconnectors) d();
            disconnectors.clear();
        }

    };

}
}
