#include "engine/engine.hpp"
#include "core/file.hpp"
#include "core/math/geometry.hpp"

namespace window = odin5::platform::window;
namespace win_enm = window::enm;

glm::quat look_at(glm::vec3 from, glm::vec3 target, glm::vec3 up = {0.f, 1.f, 0.f}) {
    return glm::quatLookAt(glm::normalize(target - from), up);
}

void run() {
    odin5::engine::engine engine{}; // 3x!!!

    auto monitor_size = static_cast<glm::vec2>(engine.window_api.get_monitor_size(engine.window_api.get_main_monitor()));

    window::window_create_info wci = { .icon_path = "./image.png", .window_name = "odin_1", .window_size = monitor_size * 0.5f, .window_pos = monitor_size * glm::vec2{0.f, 0.25f} };
    auto scene_view = engine.create_scene_view(wci);
    auto scene_view0 = engine.create_scene_view(wci);

    scene_view.render_window.key.connect([&](auto key, auto action, auto){
        if (key == win_enm::input::keys::escape and action == win_enm::input::action::press)
            engine.runtime_manager.terminate();
        }
    );

    scene_view.render_window.key.connect([&](auto key, auto action, auto){
        if (key == win_enm::input::keys::f11 and action == win_enm::input::action::press) {
            scene_view.render_window.toggle_fullscreen();
        }
    });

    auto& joseph = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/JOSEPH.glb"));
    auto& azariah = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/SMALL_RIAH.glb")); // sorry for the slur last time, didnt realize that was the file name
    auto& arda = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/ARDAGRAPES.glb"));
    auto& jordyn = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/JORDI.glb"));
    auto& charles = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/CHARLES.glb"));
    auto& jaidon = scene_view.add_model(odin5::file::fastgltf::load("C:/Users/bicer/Downloads/JAIDON.glb"));

    scene_view.camera.transform.position = {0.f, 0.f, 10.f};

    engine.runtime_manager.logic_step.connect([&](double dt){
        static glm::vec2 mouse_last_pos = engine.window_api.get_mouse_position(scene_view.render_window.wn_key);
        static double elapsed_dt = 0;
        static uint32_t elapsed_frames = 0;
        static float s = 0.03f;

        elapsed_dt += dt;
        elapsed_frames++;

        auto phase = elapsed_dt;

        namespace omgct = odin5::math::geometry::compile_time;
        for (int i = 0; i < scene_view.models.size(); i++) {
            auto& model = scene_view.models[i];
            double distance = 2.f;
            auto local_phase = phase + 2.0 * i * odin5::math::geometry::constants::pi / static_cast<int32_t>(scene_view.models.size());
            model.transform.position = {
                omgct::cos(local_phase) * distance,
                0.f,
                omgct::sin(local_phase) * distance
            };
            model.transform.orientation = look_at(scene_view.camera.transform.position, model.transform.position);
        }

        scene_view.camera.fov = scene_view.render_window.key_state(win_enm::input::keys::q) ? glm::mix(scene_view.camera.fov, glm::radians(60.f), 10.f * dt) : scene_view.camera.fov = glm::mix(scene_view.camera.fov, glm::radians(90.f), 10.f * dt);

        glm::vec2 mouse_delta = (scene_view.render_window.get_mouse_position() - mouse_last_pos) * 0.2f;

        glm::quat yaw = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.x)), glm::vec3{0.f, 1.f, 0.f});
        glm::quat pitch = glm::angleAxis(glm::radians(static_cast<float>(mouse_delta.y)), glm::vec3{1.f, 0.f, 0.f});

        if (scene_view.render_window.mouse_state(win_enm::input::mouse_button::e2)) scene_view.camera.transform.orientation = yaw * scene_view.camera.transform.orientation * pitch;

        mouse_last_pos = scene_view.render_window.get_mouse_position();

        if (scene_view.render_window.key_state(win_enm::input::keys::w)) scene_view.camera.transform.position += scene_view.camera.transform.z_normal() * s;
        if (scene_view.render_window.key_state(win_enm::input::keys::a)) scene_view.camera.transform.position += scene_view.camera.transform.x_normal() * s * -1.f;
        if (scene_view.render_window.key_state(win_enm::input::keys::s)) scene_view.camera.transform.position += scene_view.camera.transform.z_normal() * s * -1.f;
        if (scene_view.render_window.key_state(win_enm::input::keys::d)) scene_view.camera.transform.position += scene_view.camera.transform.x_normal() * s;
        if (scene_view.render_window.key_state(win_enm::input::keys::space)) scene_view.camera.transform.position += scene_view.camera.transform.y_normal() * s;
        if (scene_view.render_window.key_state(win_enm::input::keys::left_control)) scene_view.camera.transform.position += scene_view.camera.transform.y_normal() * s * -1.f;
    });

    engine.runtime_manager.loop([&]{ return !scene_view.render_window.should_close(); });
}

int main() {
    run();
}
