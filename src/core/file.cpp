#include "core/file.hpp"
#include "core/enum.hpp"
#include "core/utilities.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <stb_image.h>
#include <fastgltf/core.hpp>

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

odin5::msh::mesh odin5::file::fastgltf::load(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p) {
    odin5::util::no_op(error_p);
    odin5::msh::mesh ret;

    return ret;
}
