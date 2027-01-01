#pragma once
#include "core/utilities.hpp"
#include <cstdint>

namespace odin5{
namespace math{

    namespace constants {
        constexpr double e = 2.71828182846;
    }

    constexpr uint64_t align_up_to(uint64_t base, uint64_t up_to) {
        return (base + up_to - 1) / up_to * up_to;
    }

    constexpr double abs(double x) {
        if (x >= 0.0) {
            return x;
        }
        else {
            return -x;
        }
    } // |x|

    constexpr int8_t sign(double x) {
        if (x == 0.0) return static_cast<int8_t>(x);
        return static_cast<int8_t>(abs(x) / x);
    }

    constexpr double floor(double x) {
        int64_t i = static_cast<int64_t>(x);
        return static_cast<double>(static_cast<double>(i) > x ? i - 1 : i);
    }

    constexpr double ceil(double x) {
        return -floor(-x);
    }

    constexpr double mod(double x, double m) {
        return static_cast<double>(x - floor(x / m) * m);
    } // x % m

    template <typename func_t, typename... args_t>
    constexpr double summation(int64_t u, int64_t p, func_t&& f, args_t... args) {
        double sum = 0.f;
        for (int64_t n = p; n <= u; n++) {
            sum += f(static_cast<double>(n), args...);
        }
        return sum;
    } // Σᵘₙ₌ₚ f(n, args...)

    constexpr double ln(double x) { //notmine
        if (x != x) return x;
        if (x < 0.0) return std::numeric_limits<double>::quiet_NaN();
        if (x == 0.0) return -std::numeric_limits<double>::infinity();
        if (x == std::numeric_limits<double>::infinity()) return x;

        constexpr double LN2 = 0.693147180559945309417;
        constexpr double SQRT2 = 1.41421356237309504880;

        uint64_t bits = std::bit_cast<uint64_t>(x);
        int64_t exponent = static_cast<int64_t>((bits >> 52) & 0x7FF) - 1023;

        if (exponent == -1023) {
            x *= 18014398509481984.0;
            bits = std::bit_cast<uint64_t>(x);
            exponent = static_cast<int64_t>((bits >> 52) & 0x7FF) - 1023 - 54;
        }

        bits = (bits & 0x000FFFFFFFFFFFFFULL) | 0x3FF0000000000000ULL;
        double m = std::bit_cast<double>(bits);

        if (m > SQRT2) {
            m *= 0.5;
            exponent += 1;
        }

        double y = (m - 1.0) / (m + 1.0);
        double y2 = y * y;

        double poly = 1.0 / 19.0;
        poly = poly * y2 + (1.0 / 17.0);
        poly = poly * y2 + (1.0 / 15.0);
        poly = poly * y2 + (1.0 / 13.0);
        poly = poly * y2 + (1.0 / 11.0);
        poly = poly * y2 + (1.0 / 9.0);
        poly = poly * y2 + (1.0 / 7.0);
        poly = poly * y2 + (1.0 / 5.0);
        poly = poly * y2 + (1.0 / 3.0);
        poly = poly * y2 + 1.0;

        double ln_m = 2.0 * y * poly;

        constexpr double LN2_HI = 6.93147180369123816490e-01;
        constexpr double LN2_LO = 1.90821492927058770002e-10;
        double e = static_cast<double>(exponent);

        return e * LN2_HI + (ln_m + e * LN2_LO);
    } // ln(x)

    constexpr double log(double b, double x) {
        return ln(x) / ln(b);
    } // logᵦ(x)

    constexpr double pow2(int n) { //notmine
        return std::bit_cast<double>(static_cast<std::uint64_t>(n + 1023) << 52);
    } // 2ⁿ

    constexpr double exp(double x) { //notmine
        if (x != x) return x;
        if (x > 709.782712893384) return std::numeric_limits<double>::infinity();
        if (x < -745.1332191019412) return 0.0;

        constexpr double INV_LN2 = 1.44269504088896340736;
        constexpr double LN2_HI = 6.93147180369123816490e-01;
        constexpr double LN2_LO = 1.90821492927058770002e-10;

        // nearest integer to x / ln2
        int k = static_cast<int>(x * INV_LN2 + (x < 0 ? -0.5 : 0.5));
        double r = (x - k * LN2_HI) - k * LN2_LO;   // |r| <= ~0.347

        // Taylor series up to r^13, in nested form
        double p = 1.0;
        for (int i = 13; i > 0; --i) p = 1.0 + r * p / i;

        // two steps, because 2^1024 alone doesn't fit in a double
        return p * pow2(k / 2) * pow2(k - k / 2);
    } // eˣ

    constexpr double pow(double b, double x) { //notmine
        if (x == 0.0 || b == 1.0) return 1.0;
        if (b != b) return b;
        if (x != x) return x;

        constexpr double INF = std::numeric_limits<double>::infinity();
        constexpr double TWO53 = 9007199254740992.0;

        const bool neg = std::bit_cast<std::uint64_t>(b) >> 63;  // catches -0.0 too
        const double a = neg ? -b : b;                           // |b|

        // is x an integer, and is it odd? (doubles >= 2^53 are all even integers)
        bool is_int = true, odd = false;
        if (x > -TWO53 && x < TWO53) {
            const auto i = static_cast<long long>(x);
            is_int = static_cast<double>(i) == x;
            odd = is_int && (i & 1);
        }

        // e.g. (-8)^0.5 has no real answer
        if (neg && !is_int && a != 0.0 && a != INF)
            return std::numeric_limits<double>::quiet_NaN();

        double result = 1.0;                                     // covers |b| == 1
        if (a == 0.0)      result = x < 0 ? INF : 0.0;
        else if (a == INF) result = x < 0 ? 0.0 : INF;
        else if (a != 1.0) {
            // clamp so x * ln(a) can't overflow at compile time
            const double c = x > 1e20 ? 1e20 : (x < -1e20 ? -1e20 : x);
            result = exp(c * ln(a));
        }

        return (neg && odd) ? -result : result;
    } // bˣ

    constexpr double ipow(double base, int64_t exponent) {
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
    } // bˣ --for integers x only

    constexpr double sqrt(double x) { //notmine
        if (x == 0.0 || x != x || x == std::numeric_limits<double>::infinity()) return x;
        if (x < 0.0) return std::numeric_limits<double>::quiet_NaN();

        const double y = exp(0.5 * ln(x));
        return 0.5 * (y + x / y);
    } // √x

    constexpr double root(double n, double x) { //notmine
        const double r = mod(n, 2.0);
        if (x < 0.0 && (r == 1.0 || r == -1.0))
            return -pow(-x, 1.0 / n);
        return pow(x, 1.0 / n);
    } // ⁿ√x

    template <typename func_t>
    constexpr double integrate(double l, double h, int32_t a, func_t&& f) {
        if (a <= 0.00000001) return 0;
        const double width = h - l;
        const double t = width / a;
        return summation(a, 1, [&](double n){ return f((l + n * t) - t/2); }) * t;
    } // ∫ₗʰ f(t)dt --expects a function f(x), not multidimensional

    constexpr int64_t ifactorial(int64_t x) {
        int64_t applied = 1;
        for (int64_t i{0}; i < x - 1; i++) {
            applied *= x - i;
        }
        return applied;
    } // x! --only for every positive integer x

    constexpr double gamma(double z) {
        return integrate(0, z + 10 * sqrt(z) + 40, 1000, [z](double t){ return pow(t, z-1)*exp(-t); });
    } // Γ(z)

    constexpr double factorial(double x) {
        return gamma(x + 1);
    } // x!

}
}
