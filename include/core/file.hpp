#pragma once
#include "core/enum.hpp"
#include "core/material.hpp"
#include "core/mesh.hpp"
#include "core/model.hpp"
#include "core/utilities.hpp"
#include <concepts>
#include <span>
#include <string>
#include <vector>
#include <fstream>
#include "core/image.hpp"

namespace odin5{
namespace file{

    namespace detail{
        using file_path_t = std::string_view;
        template <typename t>
        concept is_file_read_t_v = std::same_as<t, std::vector<uint8_t>> or std::same_as<t, std::string>;
        inline void error_ptr(odin5::enm::error_t error_as, odin5::enm::error_ptr_t error_p) {
            if (error_p) {
                *error_p = error_as;
                odin5::util::error_if(static_cast<bool>(error_as), std::string{"file err, code = " + std::to_string(error_as.value)}.c_str());
            }
        }
    }

    [[nodiscard]] bool exists(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p = nullptr);
    [[nodiscard]] uint64_t size(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p = nullptr);

    template <odin5::file::detail::is_file_read_t_v ret_t = std::vector<uint8_t>>
    [[nodiscard]] ret_t read(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p = nullptr) {
        std::string local_copy = std::string{path};
        odin5::file::detail::error_ptr(odin5::enm::err::NONE, error_p);
        if (!odin5::file::exists(path, error_p)) {
            odin5::file::detail::error_ptr(odin5::enm::err::FILE_NOT_FOUND, error_p);
            odin5::util::print_location("failed to load file");
            return {};
        }
        std::ifstream file;
        if constexpr (std::same_as<ret_t, std::vector<uint8_t>>) {
            file = std::ifstream{local_copy, std::ios::binary};
        }
        else {
            file = std::ifstream{local_copy};
        }

        if (!file.is_open()) {
            odin5::file::detail::error_ptr(odin5::enm::err::FILE_COULD_NOT_BE_OPENED, error_p);
            odin5::util::print_location("failed to load file");
            return {};
        }

        std::streamsize size = static_cast<int32_t>(odin5::file::size(path));

        file.seekg(0, std::ios::beg);

        ret_t buffer;
        buffer.resize(size);

        if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
            odin5::file::detail::error_ptr(odin5::enm::err::FILE_COULD_NOT_BE_READ, error_p);
            odin5::util::print_location("failed to load file");
            return {};
        }

        return buffer;
    }

    namespace stb{
    namespace image{
        [[nodiscard]] odin5::img::image load(odin5::file::detail::file_path_t path, odin5::img::enm::channel_count_t channel_count = 0, odin5::enm::error_ptr_t error_p = nullptr);
        [[nodiscard]] odin5::img::image load_from_memory(const void* data, uint32_t size, odin5::img::enm::channel_count_t channel_count = odin5::img::enm::channel_count::rgba);
    }
    }

    namespace fastgltf{
        [[nodiscard]] odin5::mdl::model load(odin5::file::detail::file_path_t path, odin5::enm::error_ptr_t error_p = nullptr);
    }

}
}
