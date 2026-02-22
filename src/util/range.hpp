#pragma once

#include <limits>
#include <stddef.h>

// Accumulate max and min values
template <typename T = size_t>
struct Range {
    T min = std::numeric_limits<T>::max();
    T max = std::numeric_limits<T>::min();

    constexpr void update(T val) {
        if (val < min) min = val;
        if (val > max) max = val;
    }
};