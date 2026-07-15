#pragma once

#include <cstddef>
#include <cmath>
#include <string>

namespace zvcr {

    [[nodiscard]]
    auto floorDiv(int32_t a, int32_t b) -> int32_t;

    [[nodiscard]]
    auto roundToEven(double x) -> int32_t;

    [[nodiscard]]
    auto mod(int32_t a, int32_t b) -> int32_t;

    void hashCombine(size_t &seed, size_t value);

    constexpr auto zero(const double x) -> bool {
        return std::fabs(x) <= std::numeric_limits<double>::epsilon();
    }

    constexpr auto zero(const float x) -> bool {
        return std::fabs(x) <= std::numeric_limits<float>::epsilon();
    }

    constexpr auto nonzero(const double x) -> bool {
        return std::fabs(x) > std::numeric_limits<double>::epsilon();
    }

    constexpr auto nonzero(const float x) -> bool {
        return std::fabs(x) > std::numeric_limits<float>::epsilon();
    }

    template<typename T, typename... Ts>
    size_t hash(Ts... values) {
        size_t seed = 0;
        std::hash<T> hasher;
        (hashCombine(seed, hasher(values)), ...);
        return seed;
    }

}
