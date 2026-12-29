#pragma once
#include "core/math/math.hpp"

namespace odin5 {
namespace math {
namespace physics{
    namespace constants {
        constexpr double G = 6.67430 * odin5::math::pow(10, -11);
        constexpr double g = 9.81;
    }

    constexpr double newtons_universal_law_of_gravitation(double m1, double m2, double r) {
        return (constants::G * m1 * m2) / (r*r);
    }

}
}
}
