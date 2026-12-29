#include <GLFW/glfw3.h>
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
#include "engine/renderingmanager.hpp"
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

// {position, normal, uv}
// Per face, seen from outside: bottom-left, bottom-right, top-right, top-left
std::vector<odin5::math::spatial::vertex> vertices0 = {
    // +Z
    { {-0.5f, -0.5f,  0.5f}, { 0.f,  0.f,  1.f}, {0.f, 1.f} },
    { { 0.5f, -0.5f,  0.5f}, { 0.f,  0.f,  1.f}, {1.f, 1.f} },
    { { 0.5f,  0.5f,  0.5f}, { 0.f,  0.f,  1.f}, {1.f, 0.f} },
    { {-0.5f,  0.5f,  0.5f}, { 0.f,  0.f,  1.f}, {0.f, 0.f} },
    // -Z
    { { 0.5f, -0.5f, -0.5f}, { 0.f,  0.f, -1.f}, {0.f, 1.f} },
    { {-0.5f, -0.5f, -0.5f}, { 0.f,  0.f, -1.f}, {1.f, 1.f} },
    { {-0.5f,  0.5f, -0.5f}, { 0.f,  0.f, -1.f}, {1.f, 0.f} },
    { { 0.5f,  0.5f, -0.5f}, { 0.f,  0.f, -1.f}, {0.f, 0.f} },
    // +X
    { { 0.5f, -0.5f,  0.5f}, { 1.f,  0.f,  0.f}, {0.f, 1.f} },
    { { 0.5f, -0.5f, -0.5f}, { 1.f,  0.f,  0.f}, {1.f, 1.f} },
    { { 0.5f,  0.5f, -0.5f}, { 1.f,  0.f,  0.f}, {1.f, 0.f} },
    { { 0.5f,  0.5f,  0.5f}, { 1.f,  0.f,  0.f}, {0.f, 0.f} },
    // -X
    { {-0.5f, -0.5f, -0.5f}, {-1.f,  0.f,  0.f}, {0.f, 1.f} },
    { {-0.5f, -0.5f,  0.5f}, {-1.f,  0.f,  0.f}, {1.f, 1.f} },
    { {-0.5f,  0.5f,  0.5f}, {-1.f,  0.f,  0.f}, {1.f, 0.f} },
    { {-0.5f,  0.5f, -0.5f}, {-1.f,  0.f,  0.f}, {0.f, 0.f} },
    // +Y
    { {-0.5f,  0.5f,  0.5f}, { 0.f,  1.f,  0.f}, {0.f, 1.f} },
    { { 0.5f,  0.5f,  0.5f}, { 0.f,  1.f,  0.f}, {1.f, 1.f} },
    { { 0.5f,  0.5f, -0.5f}, { 0.f,  1.f,  0.f}, {1.f, 0.f} },
    { {-0.5f,  0.5f, -0.5f}, { 0.f,  1.f,  0.f}, {0.f, 0.f} },
    // -Y
    { {-0.5f, -0.5f, -0.5f}, { 0.f, -1.f,  0.f}, {0.f, 1.f} },
    { { 0.5f, -0.5f, -0.5f}, { 0.f, -1.f,  0.f}, {1.f, 1.f} },
    { { 0.5f, -0.5f,  0.5f}, { 0.f, -1.f,  0.f}, {1.f, 0.f} },
    { {-0.5f, -0.5f,  0.5f}, { 0.f, -1.f,  0.f}, {0.f, 0.f} }
};

std::vector<uint32_t> indices0 = {
     0,  1,  2,   2,  3,  0,   // +Z
     4,  5,  6,   6,  7,  4,   // -Z
     8,  9, 10,  10, 11,  8,   // +X
    12, 13, 14,  14, 15, 12,   // -X
    16, 17, 18,  18, 19, 16,   // +Y
    20, 21, 22,  22, 23, 20    // -Y
};

void run() {
    window::active_window_api window_api{};
    graphics::active_graphics_api graphics_api{{}, window_api};
    odin5::engine::runtime_manager runtime_manager{window_api};
    odin5::engine::rendering_manager rendering_manager{window_api, graphics_api, runtime_manager};

    window::monitor_key_t monitor = window_api.get_main_monitor();

    auto monitor_size = static_cast<glm::vec2>(window_api.get_monitor_size(monitor));

    odin5::platform::canvas canvas{window_api, graphics_api, { .icon_path = "./image.png", .window_name = "odin_1", .window_size = monitor_size * 0.5f, .window_pos = monitor_size * glm::vec2{0.f, 0.25f} }};

    auto canvas_rendering_key = rendering_manager.insert_canvas(canvas);

    window_api.key.connect([&](auto wn, auto key, auto action, auto){ if (wn == canvas.wn_key and key == win_enm::input::keys::escape and action == win_enm::input::action::press) runtime_manager.terminate(); });

    window_api.key.connect([&](auto wn, auto key, auto action, auto){
        if (wn == canvas.wn_key and key == win_enm::input::keys::f11 and action == win_enm::input::action::press) {
            window_api.get_fullscreen_mode(canvas.wn_key) == win_enm::fullscreen_modes::free ? window_api.set_fullscreen_mode(canvas.wn_key, win_enm::fullscreen_modes::exclusive) : window_api.set_fullscreen_mode(canvas.wn_key, win_enm::fullscreen_modes::free);
        }
    });

    auto mesh_idx = graphics_api.upload_mesh(odin5::msh::mesh{ .vertices = vertices0, .indices = indices0 });
    auto image_idx = graphics_api.upload_image(odin5::file::stb::image::load("C:/Users/bicer/Downloads/LITTLE_PERSON_AZARIAH.png", 4));

    glm::vec2 mouse_last_pos = window_api.get_mouse_position(canvas.wn_key);

    auto* rendering_context = rendering_manager.canvas_context_at(canvas_rendering_key);
    auto& camera = rendering_context->camera;

    camera.transform.position = {0.f, 0.f, 10.f};

    double elapsed_dt = 0;
    uint32_t elapsed_frames = 0;
    float s = 0.03f;

    runtime_manager.logic_step.connect([&](double dt){
        rendering_context->draw_3d_submit_info.clear();
        elapsed_dt += dt;
        elapsed_frames++;

        rendering_context->draw_3d_submit_info.push_back({mesh_idx, image_idx, odin5::math::spatial::transform_3d{.position = {0.f, 0.f, 0.f}, .orientation = glm::identity<glm::mat4>(), .scale = {20.f, 20.f, 0.2f}}});

        float x0 = elapsed_frames * 0.01f;
        int32_t segments = 64;
        for (int32_t i = 0; i < segments; i++) {
            auto aaa = (2.f * (segments / 4));
            rendering_context->draw_3d_submit_info.push_back({mesh_idx, image_idx,
                odin5::math::spatial::transform_3d{
                    .position = {odin5::math::geometry::cos(x0 + odin5::math::geometry::pi/aaa * i) * 10.f, odin5::math::geometry::sin(x0 + odin5::math::geometry::pi/aaa * i) * 10.f, 0.f}}
            });
        }


        camera.fov = window_api.key_state(canvas.wn_key, win_enm::input::keys::q) ? glm::mix(camera.fov, glm::radians(60.f), 10.f * dt) : camera.fov = glm::mix(camera.fov, glm::radians(110.f), 10.f * dt);

        glm::vec2 mouse_delta = (window_api.get_mouse_position(canvas.wn_key) - mouse_last_pos) * 0.2f;

        glm::quat yaw = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.x)), glm::vec3{0.f, 1.f, 0.f});
        glm::quat pitch = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.y)), glm::vec3{1.f, 0.f, 0.f});

        if (window_api.mouse_state(canvas.wn_key, win_enm::input::mouse_button::e2)) camera.transform.orientation = yaw * camera.transform.orientation * pitch;

        mouse_last_pos = window_api.get_mouse_position(canvas.wn_key);

        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::w)) camera.transform.position += camera.transform.z_normal() * s;
        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::a)) camera.transform.position += camera.transform.x_normal() * s * -1.f;
        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::s)) camera.transform.position += camera.transform.z_normal() * s * -1.f;
        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::d)) camera.transform.position += camera.transform.x_normal() * s;
        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::space)) camera.transform.position += camera.transform.y_normal() * s;
        if (window_api.key_state(canvas.wn_key, win_enm::input::keys::left_control)) camera.transform.position += camera.transform.y_normal() * s * -1.f;
    });

    runtime_manager.loop([&]{ return !window_api.should_close(canvas.wn_key); });
}

int main() {
    run();
}
