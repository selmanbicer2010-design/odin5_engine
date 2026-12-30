#pragma once
#include "core/image.hpp"
#include "core/math/spatial.hpp"
#include <vector>

namespace odin5 {
namespace msh {

    struct mesh {
        std::vector<odin5::math::spatial::vertex> vertices;
        std::vector<uint32_t> indices;
    };

}
}
