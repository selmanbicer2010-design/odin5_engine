#include "core/file.hpp"
#include "core/enum.hpp"
#include "core/material.hpp"
#include "core/utilities.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <stb_image.h>
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/glm_element_traits.hpp>
#include <unordered_map>

bool odin5::file::exists(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p) {
    odin5::file::detail::error_ptr(odin5::enm::err::NONE, error_p);
    std::error_code ec;
    bool result = std::filesystem::exists(path, ec);
    if (ec) {
        odin5::file::detail::error_ptr(odin5::enm::err::FILE_OS_ERROR, error_p);
    }
    return result;
}

uint64_t odin5::file::size(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p) {
    odin5::file::detail::error_ptr(odin5::enm::err::NONE, error_p);
    if (!odin5::file::exists(path, error_p)) { if (*error_p != odin5::enm::err::FILE_OS_ERROR) { odin5::file::detail::error_ptr(odin5::enm::err::FILE_NOT_FOUND, error_p); }
        return 0;
    }
    std::error_code ec;
    uint64_t size = std::filesystem::file_size(path, ec);
    if (ec) {
        odin5::file::detail::error_ptr(odin5::enm::err::FILE_OS_ERROR, error_p);
    }
    return size;
}

odin5::img::image odin5::file::stb::image::load(odin5::file::detail::file_path_t path, odin5::img::enm::channel_count_t channel_count, odin5::enm::error_ptr_t error_p) {
    odin5::util::no_op(error_p);
    odin5::img::image ret;
    uint8_t* data = stbi_load(std::string{path}.c_str(), reinterpret_cast<int32_t*>(&ret.width), reinterpret_cast<int32_t*>(&ret.height), reinterpret_cast<int32_t*>(&ret.channels), channel_count.value);
    data == nullptr ? odin5::util::throw_except<std::runtime_error>("Failed to load image with stbi") : odin5::util::no_op();
    if (channel_count.value != 0) ret.channels = channel_count;
    ret.pixels.assign(data, data + ret.width * ret.height * static_cast<uint64_t>(ret.channels.value));
    stbi_image_free(data);
    return ret;
}

odin5::img::image odin5::file::stb::image::load_from_memory(const void* data, uint32_t size, odin5::img::enm::channel_count_t channel_count) {
    odin5::img::image ret;
    int width = 0, height = 0, original_channels = 0;
    uint8_t* img_data = stbi_load_from_memory(reinterpret_cast<const uint8_t*>(data), static_cast<int>(size), &width, &height, &original_channels, channel_count.value);
    if (!img_data) odin5::util::throw_except<std::runtime_error>("failed to decode embedded image");
    ret.width = width;
    ret.height = height;
    ret.channels = channel_count;
    ret.pixels.assign(img_data, img_data + static_cast<size_t>(width) * height * channel_count.value);
    stbi_image_free(img_data);
    return ret;
}

odin5::mdl::model odin5::file::fastgltf::load(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p) {
    odin5::util::no_op(error_p);
    namespace fg = ::fastgltf;

    std::filesystem::path file_path{path};

    auto data = fg::GltfDataBuffer::FromPath(file_path);
    if (data.error() != fg::Error::None) {
        odin5::util::throw_except<std::runtime_error>("failed to read gltf file");
    }

    fg::Parser parser;
    auto asset = parser.loadGltf(data.get(), file_path.parent_path(), fg::Options::LoadExternalBuffers);
    if (asset.error() != fg::Error::None) {
        odin5::util::throw_except<std::runtime_error>("failed to parse gltf file");
    }

    odin5::mdl::model ret;

    for (const auto& source_material : asset->materials) {
        auto& material = ret.materials.emplace_back();
        const auto& pbr = source_material.pbrData;
        const auto& f = pbr.baseColorFactor;
        material.tint = {f[0], f[1], f[2], f[3]};

        if (const auto& bct = pbr.baseColorTexture; bct.has_value()) {
            if (auto ii = asset->textures[bct->textureIndex].imageIndex; ii.has_value()) {
                if (auto* source = std::get_if<fg::sources::BufferView>(&asset->images[*ii].data)) {
                    auto bytes = fg::DefaultBufferDataAdapter{}(asset.get(), source->bufferViewIndex);
                    material.image = odin5::file::stb::image::load_from_memory(bytes.data(), static_cast<uint32_t>(bytes.size()), odin5::img::enm::channel_count::rgba);
                }
            }
        }
    }

    const size_t default_material = ret.materials.size();
    ret.materials.emplace_back();

    for (const auto& mesh : asset->meshes) {
        for (const auto& prim : mesh.primitives) {
            if (prim.type != fg::PrimitiveType::Triangles) continue;

            auto position = prim.findAttribute("POSITION");
            if (position == prim.attributes.end() or !prim.indicesAccessor.has_value()) continue;

            ret.meshes.push_back({});
            auto& current_mesh = ret.meshes.back();

            ret.mesh_to_material.push_back(prim.materialIndex.has_value() ? *prim.materialIndex : default_material);

            const auto& positions = asset->accessors[position->accessorIndex];
            current_mesh.vertices.resize(positions.count);

            fg::iterateAccessorWithIndex<glm::vec3>(asset.get(), positions, [&](glm::vec3 v, size_t i) {
                current_mesh.vertices[i].position = v;
            });

            if (auto normal = prim.findAttribute("NORMAL"); normal != prim.attributes.end()) {
                fg::iterateAccessorWithIndex<glm::vec3>(asset.get(), asset->accessors[normal->accessorIndex], [&](glm::vec3 v, size_t i) {
                    current_mesh.vertices[i].normal = v;
                });
            }

            if (auto uv = prim.findAttribute("TEXCOORD_0"); uv != prim.attributes.end()) {
                fg::iterateAccessorWithIndex<glm::vec2>(asset.get(), asset->accessors[uv->accessorIndex], [&](glm::vec2 v, size_t i) {
                    current_mesh.vertices[i].uv = v;
                });
            }

            fg::iterateAccessor<uint32_t>(asset.get(), asset->accessors[*prim.indicesAccessor], [&](uint32_t index) {
                current_mesh.indices.push_back(index);
            });
        }
    }

    return ret;
}
