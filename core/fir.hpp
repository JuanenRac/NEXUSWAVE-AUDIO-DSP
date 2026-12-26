// NEXUSWAVE-AUDIO-DSP - two filter sums worked out side by side.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <cstddef>

namespace nexuswave::dsp {

// Adds taps_a[j] * a[j] to sum_a and taps_b[j] * b[j] to sum_b, for j from 0 to count - 1 in that order. Each sum waits for
// its own previous addition only, so the processor works on both at once: each result is the one of a loop on its own.
inline void add_products(const float* taps_a, const float* a, const float* taps_b, const float* b, std::size_t count,
                         double& sum_a, double& sum_b) {
    double first = sum_a;
    double second = sum_b;
    for (std::size_t j = 0; j < count; ++j) {
        first += static_cast<double>(taps_a[j]) * static_cast<double>(a[j]);
        second += static_cast<double>(taps_b[j]) * static_cast<double>(b[j]);
    }
    sum_a = first;
    sum_b = second;
}

}  // namespace nexuswave::dsp
