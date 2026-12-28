#pragma once
#include <glm/ext/vector_float4.hpp>
#include <string>
#include "core/image.hpp"
#include "core/math/spatial.hpp"
#include "core/mesh.hpp"
#include "core/utilities.hpp"
#include "platform/window/windowapi.hpp"
#include <glm/glm.hpp>

namespace odin5{
namespace platform{
namespace graphics{

    struct surface_key_t : odin5::util::type_safe_int32_wrapper<surface_key_t> { using odin5::util::type_safe_int32_wrapper<surface_key_t>::type_safe_int32_wrapper; };

    struct graphics_create_info {
        std::string application_name = "NONE_SET";
        std::string engine_name = "ODIN5";

    };

    struct graphics_dynamic_info {
        glm::vec4 viewport {0.f, 0.f, 0.f, 0.f};
        glm::vec4 scissor {0.f, 0.f, 0.f, 0.f};
        glm::vec4 clear_color {};

        glm::mat4 view_3d {1.f};
        glm::mat4 proj_3d {1.f};

    };

    struct mesh_idx_t : odin5::util::type_safe_int32_wrapper<mesh_idx_t> { using type_safe_int32_wrapper::type_safe_int32_wrapper; };
    struct image_idx_t : odin5::util::type_safe_int32_wrapper<image_idx_t> { using type_safe_int32_wrapper::type_safe_int32_wrapper; };

    struct draw_info_3d {
        mesh_idx_t mesh_idx;
        image_idx_t image_idx;
        glm::mat4 transform;
    };

    using draw_3d_submit_info_t = std::vector<draw_info_3d>;
    using draw_3d_submit_info_constref_t = const draw_3d_submit_info_t&;

    template <class graphics_interface_spec>
    struct i_graphics_api {
        using constexpr_graphics_interface_spec = odin5::util::constexpr_class<graphics_interface_spec>;
        static constexpr bool v =
            constexpr_graphics_interface_spec::template constructible_from<graphics_create_info, odin5::platform::window::active_window_api&>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::create_surface), surface_key_t, window::window_key_t>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::destroy_surface), void, surface_key_t>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_viewport), void, surface_key_t, glm::vec4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_scissor), void, surface_key_t, glm::vec4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_viewport_and_scissor), void, surface_key_t, glm::vec4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_view_3d), void, surface_key_t, glm::mat4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_proj_3d), void, surface_key_t, glm::mat4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::set_clear_color), void, surface_key_t, glm::vec4>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::draw), void, surface_key_t, draw_3d_submit_info_constref_t>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::framebuffer_resized), void, surface_key_t>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::upload_mesh), mesh_idx_t, const odin5::msh::mesh&>::v and
            constexpr_graphics_interface_spec::template has_method<decltype(&graphics_interface_spec::upload_image), image_idx_t, const odin5::img::image&>::v;
    };

    template <class graphics_interface_spec>
    concept i_graphics_api_v = i_graphics_api<graphics_interface_spec>::v;

    // template <i_graphics_api_v graphics_api_spec>
    // class graphics_api : public graphics_api_spec {
    //     using graphics_api_spec::graphics_api_spec;
    // };
}
}
}
