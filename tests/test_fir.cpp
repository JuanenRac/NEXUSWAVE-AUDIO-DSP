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

// The pair gives the very values of each filter on its own.
void the_pair_is_each_filter_on_its_own() {
    AudioLowPass alone[2];
    AudioLowPass paired[2];
    for (int channel = 0; channel < 2; ++channel) {
        alone[channel].configure(192000.0);
        paired[channel].configure(192000.0);
    }
    std::uint32_t seed = 5;
    bool same = true;
    for (std::size_t n = 0; n < 2000; ++n) {
        float left = noise(seed);
        float right = noise(seed);
        const float wanted_left = alone[0].process(left);
        const float wanted_right = alone[1].process(right);
        AudioLowPass::process_pair(paired[0], paired[1], left, right);
        same = same && left == wanted_left && right == wanted_right;
    }
    CHECK(same);
}

// Over the ceiling, against the two stages written out one after the other, with the taps of the design.
void clipper_over_the_ceiling_is_its_two_stages_in_turn() {
    const double rate = 192000.0;
    const float ceiling = 0.3F;
    constexpr double pi = 3.14159265358979323846;
    const std::size_t order = kaiser_order(70.0, 2.0 * pi * 3000.0 / rate);
    const double beta = kaiser_beta(70.0);
    const double middle = static_cast<double>(order) / 2.0;
    const auto low_pass = [&](double hertz, double offset) {
        const double cutoff = hertz / rate;
        return offset == 0.0 ? 2.0 * cutoff : std::sin(2.0 * pi * cutoff * offset) / (pi * offset);
    };
    std::vector<float> taps(order + 1);
    for (std::size_t n = 0; n <= order; ++n) {
        const double offset = static_cast<double>(n) - middle;
        const double ideal = low_pass(53000.0, offset) - low_pass(21000.0, offset) + low_pass(17000.0, offset);
        taps[n] = static_cast<float>(ideal * kaiser_window(offset / middle, beta));
    }
    const std::size_t size = taps.size();
    const std::size_t half = (size - 1) / 2;
    std::vector<float> removed[2];
    std::vector<float> audio[2];
    const auto at = [](const std::vector<float>& values, std::size_t n, std::size_t back) { return n >= back ? values[n - back] : 0.0F; };

    CompositeClipper clipper;
    ClipperConfig config;
    config.enabled = true;
    config.drive_db = 0.0F;
    clipper.configure(config, ceiling, rate);
    CHECK(clipper.delay() == 2 * half);
    std::uint32_t seed = 17;
    bool same = true;
    for (std::size_t n = 0; n < 4 * size; ++n) {
        float value = noise(seed);
        float side = 0.0F;
        const float out = clipper.process(value, 0.0F, side);
        for (int stage = 0; stage < 2; ++stage) {
            const float held = value > ceiling ? ceiling : value < -ceiling ? -ceiling : value;
            removed[stage].push_back(held - value);
            audio[stage].push_back(value);
            double sum = 0.0;
            for (std::size_t j = 0; j < size; ++j) {
                sum += static_cast<double>(taps[j]) * static_cast<double>(at(removed[stage], n, size - 1 - j));
            }
            value = at(audio[stage], n, half) + static_cast<float>(sum);
        }
        same = same && std::fabs(out - value) < 1.0e-6F;
    }
    CHECK(same);
    CHECK(clipper.clipped_samples() > 0);
}

}  // namespace

int main() {
    the_pair_is_each_filter_on_its_own();
    clipper_over_the_ceiling_is_its_two_stages_in_turn();
    low_pass_is_the_sum_of_its_taps(128000.0);
    low_pass_is_the_sum_of_its_taps(192000.0);
    clipper_under_the_ceiling_only_delays();
    return check_result();
}
