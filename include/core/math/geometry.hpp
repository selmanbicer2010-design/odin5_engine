#pragma once
#include "core/math/math.hpp"
#include <array>
#include <cstdint>

namespace odin5{
namespace math{
namespace geometry{

    namespace constants {
        constexpr double pi = 3.14159265358979323846;
        constexpr double π = pi; //haha
    }
    struct deg{};
    struct rad{};

    template <typename t>
    concept angle_measurement_v = std::same_as<t, deg> or std::same_as<t, rad>;

    using default_angle_measurement = rad;

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double normalize_trig_input(double x) {
        if constexpr(std::same_as<angle_measurement, deg>) {
            x *= constants::π/180.f;
        }
        x = odin5::math::mod(x - constants::π, 2*constants::π) - constants::π;
        return x;
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double sin(double x) {
        x = normalize_trig_input<angle_measurement>(x);
        return summation(4, 0, [](int64_t n, double x){
            int64_t n0 = 4*n + 1;
            int64_t n1 = 4*n + 3;
            return ipow(x, n0) / static_cast<double>(ifactorial(n0)) - ipow(x, n1) / static_cast<double>(ifactorial(n1));
        }, x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double cos(double x) {
        x = normalize_trig_input<angle_measurement>(x);
        return summation(4, 0, [](int64_t n, double x){
            int64_t n0 = 4*n;
            int64_t n1 = 4*n + 2;
            return ipow(x, n0) / static_cast<double>(ifactorial(n0)) - ipow(x, n1) / static_cast<double>(ifactorial(n1));
        }, x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double tan(double x) {
        return sin<angle_measurement>(x) / cos<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double csc(double x) {
        return 1.f / sin<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double sec(double x) {
        return 1.f / cos<angle_measurement>(x);
    }

    template <angle_measurement_v angle_measurement = default_angle_measurement>
    constexpr double cot(double x) {
        return 1.f / tan<angle_measurement>(x);
    }

    namespace compile_time { // stuff generated at compile time... for speed...
        namespace detail {
            constexpr int64_t N = static_cast<int64_t>(pow2(13));
            constexpr double trig_period = 2*constants::π;
            constexpr double step = trig_period/static_cast<double>(N);
            constexpr double r_step = static_cast<double>(N)/trig_period;

            constexpr std::array<double, N> generate_sin_values() {
                std::array<double, N> psv{};
                for (size_t i = 0; i < N; i++) {
                    double phase = i * step;
                    psv[i] = odin5::math::geometry::sin(phase);
                }
                return psv;
            }

            constexpr std::array<double, N> generate_cos_values() {
                std::array<double, N> pcv{};
                for (size_t i = 0; i < N; i++) {
                    double phase = i * step;
                    pcv[i] = odin5::math::geometry::cos(phase);
                }
                return pcv;
            }

            inline constexpr std::array<double, N> sin_values = generate_sin_values();
            inline constexpr std::array<double, N> cos_values = generate_cos_values();
        }

        constexpr double sin(double x) {
            int64_t i = (static_cast<int64_t>(odin5::math::floor(x * detail::r_step)) & (detail::N - 1));
            return detail::sin_values[i];
        }

        constexpr double cos(double x) {
            int64_t i = (static_cast<int64_t>(odin5::math::floor(x * detail::r_step)) & (detail::N - 1));

            return detail::cos_values[i];
        }
    }

}
}
}
