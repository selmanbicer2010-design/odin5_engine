#pragma once
#include <vector>
#include <core/mesh.hpp>
#include <core/material.hpp>

namespace odin5{
namespace mdl{
    struct model {
        std::vector<odin5::msh::mesh> meshes;
        std::vector<odin5::mtrl::material> materials;
        std::vector<size_t> mesh_to_material;
    };
}
}
