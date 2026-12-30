#pragma once
#include <glm/glm.hpp>
#include <core/image.hpp>

namespace odin5 {
namespace mtrl {

    struct material {
        glm::vec4 tint{1.f, 1.f, 1.f, 1.f};
        img::image image{};
    };

}
}
