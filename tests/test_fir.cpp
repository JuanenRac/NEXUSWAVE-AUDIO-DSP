// NEXUSWAVE-AUDIO-DSP - host tests of the two filters that keep their history in one piece: every output is the plain sum of
// the taps over the last inputs, also after the history has gone round many times and after being configured again.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "check.hpp"
#include "composite_clipper.hpp"
#include "lowpass.hpp"

using namespace nexuswave::dsp;

namespace {

float noise(std::uint32_t& seed) {
    seed = seed * 1103515245U + 12345U;
    return static_cast<float>(static_cast<int>((seed >> 16) & 0xFFFFU) - 32768) / 65536.0F;
}

void low_pass_is_the_sum_of_its_taps(double rate) {
    AudioLowPass filter;
    filter.configure(rate);
    const std::size_t length = 2 * filter.delay() + 1;
    // The answer to one impulse is the taps.
    std::vector<float> taps;
    for (std::size_t i = 0; i <= length; ++i) {
        const float out = filter.process(i == 0 ? 1.0F : 0.0F);
        if (i < length) taps.push_back(out);
        else CHECK(out == 0.0F);
    }
    filter.configure(rate);
    std::uint32_t seed = 3;
    std::vector<float> in;
    bool same = true;
    for (std::size_t n = 0; n < 5 * length; ++n) {
        in.push_back(noise(seed));
        double wanted = 0.0;
        for (std::size_t k = 0; k < length && k <= n; ++k) {
            wanted += static_cast<double>(taps[k]) * static_cast<double>(in[n - k]);
        }
        same = same && std::fabs(filter.process(in[n]) - static_cast<float>(wanted)) < 1.0e-6F;
    }
    CHECK(same);
}

// Under the ceiling nothing is taken away, so the clipper is only its delay, the drive aside.
void clipper_under_the_ceiling_only_delays() {
    CompositeClipper clipper;
    ClipperConfig config;
    config.enabled = true;
    config.drive_db = 0.0F;
    for (int round = 0; round < 2; ++round) {
        clipper.configure(config, 0.9F, 192000.0);
        const std::size_t delay = clipper.delay();
        std::uint32_t seed = 11;
        std::vector<float> in;
        bool same = true;
        for (std::size_t n = 0; n < 4 * delay; ++n) {
            in.push_back(noise(seed));
            float side = 0.0F;
            const float out = clipper.process(in[n], -in[n], side);
            const float wanted = n >= delay ? in[n - delay] : 0.0F;
            same = same && out == wanted && side == -wanted;
        }
        CHECK(same);
        CHECK(clipper.clipped_samples() == 0);
    }
}

}  // namespace

int main() {
    low_pass_is_the_sum_of_its_taps(128000.0);
    low_pass_is_the_sum_of_its_taps(192000.0);
    clipper_under_the_ceiling_only_delays();
    return check_result();
}
