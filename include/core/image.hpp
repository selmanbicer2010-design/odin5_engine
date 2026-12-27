#pragma once

#include "core/utilities.hpp"
#include <cstdint>
#include <vector>

namespace odin5{
namespace img{

    namespace enm{
        struct channel_t : odin5::util::type_safe_int32_wrapper<channel_t> { using odin5::util::type_safe_int32_wrapper<channel_t>::type_safe_int32_wrapper; };
        namespace channels{
            constexpr channel_t red = 0;
            constexpr channel_t green = 1;
            constexpr channel_t blue = 2;
            constexpr channel_t alpha = 3;
            constexpr channel_t r = red;
            constexpr channel_t g = green;
            constexpr channel_t b = blue;
            constexpr channel_t a = alpha;
        }
        struct channel_count_t : odin5::util::type_safe_int32_wrapper<channel_count_t> { using odin5::util::type_safe_int32_wrapper<channel_count_t>::type_safe_int32_wrapper; };
        namespace channel_count{
            constexpr channel_count_t r = 1;
            constexpr channel_count_t rg = 2;
            constexpr channel_count_t rgb = 3;
            constexpr channel_count_t rgba = 4;
        }
    }

    struct image {
        std::vector<uint8_t> pixels{};
        uint64_t width{1};
        uint64_t height{1};
        enm::channel_count_t channels{enm::channel_count::rgba};

        uint8_t& operator[](uint64_t x, uint64_t y, enm::channel_t channel) {
            return pixels[static_cast<size_t>((x + y * width) * static_cast<uint64_t>(channels.value) + static_cast<uint64_t>(channel.value))];
        }
        const uint8_t& operator[](uint64_t x, uint64_t y, enm::channel_t channel) const {
            return pixels[static_cast<size_t>((x + y * width) * static_cast<uint64_t>(channels.value) + static_cast<uint64_t>(channel.value))];
        }
    };

}
}
