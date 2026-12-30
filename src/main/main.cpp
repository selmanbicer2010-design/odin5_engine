#include <GLFW/glfw3.h>
#include <cmath>
#include <glm/ext.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/quaternion_float.hpp>
#include <glm/ext/vector_int2.hpp>
#include <glm/gtc/epsilon.hpp>
#include <glm/trigonometric.hpp>
#include "core/file.hpp"
#include "core/math/math.hpp"
#include "core/math/spatial.hpp"
#include "core/mesh.hpp"
#include "core/utilities.hpp"
#include "engine/renderutils.hpp"
#include "engine/runtimemanager.hpp"
#include "platform/canvas.hpp"
#include "platform/graphics/graphicsapi.hpp"
#include "platform/graphics/igraphicsapi.hpp"
#include "platform/window/iwindowapi.hpp"
#include "platform/window/windowapi.hpp"
#include "platform/window/windowapienum.hpp"
#include "core/math/geometry.hpp"

namespace window = odin5::platform::window;
namespace win_enm = window::enm;
namespace graphics = odin5::platform::graphics;

void run() {
    window::active_window_api window_api{};
    graphics::active_graphics_api graphics_api{{}, window_api};
    odin5::engine::runtime_manager runtime_manager{window_api};

    auto monitor_size = static_cast<glm::vec2>(window_api.get_monitor_size(window_api.get_main_monitor()));

    odin5::engine::rendering_canvas rendering_canvas{runtime_manager, {window_api, graphics_api, { .icon_path = "./image.png", .window_name = "odin_1", .window_size = monitor_size * 0.5f, .window_pos = monitor_size * glm::vec2{0.f, 0.25f} }}};
    odin5::engine::rendering_canvas rc{runtime_manager, {window_api, graphics_api, { .icon_path = "./image.png", .window_name = "odin_1", .window_size = monitor_size * 0.5f, .window_pos = monitor_size * glm::vec2{0.f, 0.25f} }}};


    window_api.key.connect([&](auto wn, auto key, auto action, auto){ if (wn == rendering_canvas.canvas.wn_key and key == win_enm::input::keys::escape and action == win_enm::input::action::press) runtime_manager.terminate(); });

    window_api.key.connect([&](auto wn, auto key, auto action, auto){
        if (wn == rendering_canvas.canvas.wn_key and key == win_enm::input::keys::f11 and action == win_enm::input::action::press) {
            window_api.get_fullscreen_mode(rendering_canvas.canvas.wn_key) == win_enm::fullscreen_modes::free ? window_api.set_fullscreen_mode(rendering_canvas.canvas.wn_key, win_enm::fullscreen_modes::exclusive) : window_api.set_fullscreen_mode(rendering_canvas.canvas.wn_key, win_enm::fullscreen_modes::free);
        }
    });

    odin5::engine::renderable_model portal_gun_model{graphics_api, odin5::file::fastgltf::load("C:/ZedProjects/odin5/hd_portalgun_remastered.glb")};

    glm::vec2 mouse_last_pos = window_api.get_mouse_position(rendering_canvas.canvas.wn_key);

    rendering_canvas.camera.transform.position = {0.f, 0.f, 10.f};

    double elapsed_dt = 0;
    uint32_t elapsed_frames = 0;
    float s = 0.03f;

    runtime_manager.logic_step.connect([&](double dt){
        rendering_canvas.draw_3d_submit_info.clear();
        elapsed_dt += dt;
        elapsed_frames++;

        for (auto& rm : portal_gun_model.renderable_meshes) {
            rendering_canvas.draw_3d_submit_info.push_back({rm.mesh_index, rm.image_index, portal_gun_model.transform, rm.tint});
        }

        float x0 = elapsed_frames * 0.01f * (window_api.key_state(rendering_canvas.canvas.wn_key, odin5::platform::window::enm::input::keys::o) ? 10.f : 1.f);
        int32_t segments = 64;
        for (int32_t i = 0; i < segments; i++) {
            auto aaa = (2.f * (segments / 4));
            using namespace odin5::math::geometry;
            auto transform = odin5::math::spatial::transform_3d{.position = {cos(x0 + pi/aaa * i) * 10.f, sin(x0 + pi/aaa * i) * 10.f, 0.f}};
            for (auto& rm : portal_gun_model.renderable_meshes) {
                rc.draw_3d_submit_info.push_back({rm.mesh_index, rm.image_index, transform, rm.tint});
            }
        }

        rendering_canvas.camera.fov = window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::q) ? glm::mix(rendering_canvas.camera.fov, glm::radians(60.f), 10.f * dt) : rendering_canvas.camera.fov = glm::mix(rendering_canvas.camera.fov, glm::radians(110.f), 10.f * dt);

        glm::vec2 mouse_delta = (window_api.get_mouse_position(rendering_canvas.canvas.wn_key) - mouse_last_pos) * 0.2f;

        glm::quat yaw = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.x)), glm::vec3{0.f, 1.f, 0.f});
        glm::quat pitch = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.y)), glm::vec3{1.f, 0.f, 0.f});

        if (window_api.mouse_state(rendering_canvas.canvas.wn_key, win_enm::input::mouse_button::e2)) rendering_canvas.camera.transform.orientation = yaw * rendering_canvas.camera.transform.orientation * pitch;

        mouse_last_pos = window_api.get_mouse_position(rendering_canvas.canvas.wn_key);

        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::w)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.z_normal() * s;
        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::a)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.x_normal() * s * -1.f;
        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::s)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.z_normal() * s * -1.f;
        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::d)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.x_normal() * s;
        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::space)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.y_normal() * s;
        if (window_api.key_state(rendering_canvas.canvas.wn_key, win_enm::input::keys::left_control)) rendering_canvas.camera.transform.position += rendering_canvas.camera.transform.y_normal() * s * -1.f;
    });

    runtime_manager.loop([&]{ return !window_api.should_close(rendering_canvas.canvas.wn_key); });
}

int main() {
    run();
}
