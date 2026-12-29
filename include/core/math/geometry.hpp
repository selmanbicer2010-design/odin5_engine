#pragma once
#include "core/math/math.hpp"
#include <cstdint>
#include <glm/ext/scalar_constants.hpp>

namespace odin5{
namespace math{
namespace geometry{

    constexpr float pi = glm::pi<float>();
    constexpr float π = pi; //haha
    struct deg{};
    struct rad{};

    template <typename t>
    concept angle_measurement_v = std::same_as<t, deg> or std::same_as<t, rad>;

    using default_angle_measurement = rad;

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float normalize_trig_input(float x) {
        if constexpr(std::same_as<angle_measurement, deg>) {
            x *= π/180.f;
        }
        x = fmod(x - π, 2*π) - π;
        return x;
    }



    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float sin(float x) {
        x = normalize_trig_input<angle_measurement>(x);
        return summation(4, 0, [](int64_t n, float x){
            int64_t n0 = 4*n + 1;
            int64_t n1 = 4*n + 3;
            return static_cast<float>(pow(x, n0)) / static_cast<float>(factorial(n0)) - static_cast<float>(pow(x, n1)) / static_cast<float>(factorial(n1));
        }, x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float cos(float x) {
        x = normalize_trig_input<angle_measurement>(x);
        return summation(4, 0, [](int64_t n, float x){
            int64_t n0 = 4*n;
            int64_t n1 = 4*n + 2;
            return static_cast<float>(pow(x, n0)) / static_cast<float>(factorial(n0)) - static_cast<float>(pow(x, n1)) / static_cast<float>(factorial(n1));
        }, x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float tan(float x) {
        return sin<angle_measurement>(x) / cos<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float csc(float x) {
        return 1.f / sin<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float sec(float x) {
        return 1.f / cos<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr float cot(float x) {
        return 1.f / tan<angle_measurement>(x);
    }

}
}
}
