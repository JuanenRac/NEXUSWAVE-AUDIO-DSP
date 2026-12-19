// NEXUSWAVE-AUDIO-DSP - linear-phase low-pass that keeps the audio below the pilot.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.

#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace nexuswave::dsp {

// Passes up to 15 kHz and attenuates from 19 kHz up (windowed sinc with a Kaiser window, about 70 dB).
class AudioLowPass {
public:
    static constexpr double kPassHz = 15000.0;
    static constexpr double kStopHz = 19000.0;
    static constexpr double kAttenuationDb = 70.0;

    void configure(double sample_rate) {
        constexpr double pi = 3.14159265358979323846;
        const double transition = 2.0 * pi * (kStopHz - kPassHz) / sample_rate;
        const double beta = 0.1102 * (kAttenuationDb - 8.7);
        std::size_t order = static_cast<std::size_t>(std::ceil((kAttenuationDb - 7.95) / (2.285 * transition)));
        order += order % 2;
        const double cutoff = (kPassHz + kStopHz) / 2.0 / sample_rate;
        const double middle = static_cast<double>(order) / 2.0;
        taps_.assign(order + 1, 0.0F);
        std::vector<double> ideal(order + 1);
        double total = 0.0;
        for (std::size_t n = 0; n <= order; ++n) {
            const double offset = static_cast<double>(n) - middle;
            const double sinc = offset == 0.0 ? 2.0 * cutoff : std::sin(2.0 * pi * cutoff * offset) / (pi * offset);
            const double edge = offset / middle;
            ideal[n] = sinc * bessel_i0(beta * std::sqrt(1.0 - edge * edge)) / bessel_i0(beta);
            total += ideal[n];
        }
        for (std::size_t n = 0; n <= order; ++n) {
            taps_[n] = static_cast<float>(ideal[n] / total);
        }
        history_.assign(order + 1, 0.0F);
        next_ = 0;
    }

    // Delay of the filter, in samples.
    std::size_t delay() const { return taps_.empty() ? 0 : (taps_.size() - 1) / 2; }

    float process(float input) {
        history_[next_] = input;
        next_ = (next_ + 1) % history_.size();
        double sum = 0.0;
        std::size_t at = next_;
        for (const float tap : taps_) {
            sum += static_cast<double>(tap) * static_cast<double>(history_[at]);
            at = at + 1 == history_.size() ? 0 : at + 1;
        }
        return static_cast<float>(sum);
    }

private:
    static double bessel_i0(double x) {
        double term = 1.0;
        double sum = 1.0;
        for (int k = 1; k < 40; ++k) {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }
        return sum;
    }

    std::vector<float> taps_;
    std::vector<float> history_;
    std::size_t next_ = 0;
};

}  // namespace nexuswave::dsp
