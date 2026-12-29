#pragma once
#include "core/utilities.hpp"
#include <cstdint>

namespace odin5{
namespace math{

    constexpr uint64_t align_up_to(uint64_t base, uint64_t up_to) {
        return (base + up_to - 1) / up_to * up_to;
    }

    constexpr double pow(double base, int64_t exponent) {
        double result = 1;
        if (exponent > 0) {
            for (int64_t i {0}; i < exponent; i++) {
                result *= base;
            }
        }
        else {
            for (int64_t i {0}; i < (exponent * -1); i++) {
                result /= base;
            }
        }
        return result;
    }

    constexpr int64_t factorial(int64_t x) {
        int64_t applied = 1;
        for (int64_t i{0}; i < x - 1; i++) {
            applied *= x - i;
        }
        return applied;
    }

    template <typename func_t, typename... args_t>
    constexpr float summation(int64_t upper_limit, int64_t n_begin, func_t&& f, args_t... args) {
        float sum = 0.f;
        for (int64_t n = n_begin; n <= upper_limit; n++) {
            sum += f(n, args...);
        }
        return sum;
    }

    constexpr float floor(float x) {
        int64_t i = static_cast<int64_t>(x);
        return static_cast<float>(i > x ? i - 1 : i);
    }

    constexpr float fmod(float x, float m) {
        return x - floor(x / m) * m;
    }

}
}
