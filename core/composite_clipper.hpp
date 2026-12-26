// NEXUSWAVE-AUDIO-DSP - clipper of the audio part of the composite that keeps the pilot and the RDS clean.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// The audio part (sum and 38 kHz difference) is driven into a clipper. What the clipper takes away is filtered before it is
// taken from the signal: nothing of it is left around the 19 kHz pilot nor above 54.5 kHz, where the RDS lives. The filter
// brings back part of the peaks, so the stage is run twice; what is still over the ceiling is for the peak limiter.

#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "fir.hpp"
#include "kaiser.hpp"

namespace nexuswave::dsp {

struct ClipperConfig {
    bool enabled = false;
    float drive_db = 2.0F;  // how far the audio is pushed into the clipper (0 to 6)
};

inline bool clipper_config_is_valid(const ClipperConfig& config) { return config.drive_db >= 0.0F && config.drive_db <= 6.0F; }

// Allocates only in configure(); process() never does.
class CompositeClipper {
public:
    static constexpr int kStages = 2;

    void configure(const ClipperConfig& config, float ceiling, double sample_rate) {
        ceiling_ = ceiling;
        drive_ = static_cast<float>(std::pow(10.0, static_cast<double>(config.drive_db) / 20.0));
        design(sample_rate);
        for (Stage& stage : stages_) {
            stage.removed.assign(2 * taps_.size(), 0.0F);
            stage.audio.assign(taps_.size(), 0.0F);
            stage.side.assign(taps_.size(), 0.0F);
            stage.next = 0;
        }
        clipped_ = 0;
    }

    // Samples of delay that the clipper puts on the audio and on the side signal.
    std::size_t delay() const { return taps_.empty() ? 0 : kStages * ((taps_.size() - 1) / 2); }
    // Samples that went into the first stage over the ceiling.
    std::uint64_t clipped_samples() const { return clipped_; }

    float process(float audio, float side, float& side_delayed) {
        float value = audio * drive_;
        if (value > ceiling_ || value < -ceiling_) {
            ++clipped_;
        }
        static_assert(kStages == 2, "the two sums are worked out side by side");
        Stage& first = stages_[0];
        Stage& second = stages_[1];
        const std::size_t size = taps_.size();
        const Taken one = take(first, value, side);
        // All of the second sum but its newest term is known before the first stage answers: the two go side by side.
        const float* known = second.removed.data() + second.next + 1;
        double first_sum = 0.0;
        double second_sum = 0.0;
        add_products(taps_.data(), one.oldest, taps_.data(), known, size - 1, first_sum, second_sum);
        first_sum += static_cast<double>(taps_[size - 1]) * static_cast<double>(one.oldest[size - 1]);
        const Taken two = take(second, one.audio + static_cast<float>(first_sum), one.side);
        second_sum += static_cast<double>(taps_[size - 1]) * static_cast<double>(two.oldest[size - 1]);
        side_delayed = two.side;
        return two.audio + static_cast<float>(second_sum);
    }

private:
    struct Stage {
        std::vector<float> removed;  // what the clipper takes away
        std::vector<float> audio;
        std::vector<float> side;
        std::size_t next = 0;
    };

    // What a stage gives back for the sample it has just taken: the delayed audio and side, and what the clipper took away
    // of the last size samples in one piece, the newest last.
    struct Taken {
        const float* oldest;
        float audio;
        float side;
    };

    Taken take(Stage& stage, float audio, float side) {
        const std::size_t size = taps_.size();
        const std::size_t middle = (size - 1) / 2;
        const float held = audio > ceiling_ ? ceiling_ : audio < -ceiling_ ? -ceiling_ : audio;
        stage.removed[stage.next] = held - audio;
        stage.removed[stage.next + size] = held - audio;
        stage.audio[stage.next] = audio;
        stage.side[stage.next] = side;
        const std::size_t old = (stage.next + size - middle) % size;
        stage.next = stage.next + 1 == size ? 0 : stage.next + 1;
        return Taken{stage.removed.data() + stage.next, stage.audio[old], stage.side[old]};
    }

    // Low-pass at 53 kHz minus a band from 17 to 21 kHz (windowed sinc with a Kaiser window, 3 kHz transitions, 70 dB).
    void design(double sample_rate) {
        constexpr double pi = 3.14159265358979323846;
        constexpr double attenuation = 70.0;
        const std::size_t order = kaiser_order(attenuation, 2.0 * pi * 3000.0 / sample_rate);
        const double beta = kaiser_beta(attenuation);
        const double middle = static_cast<double>(order) / 2.0;
        const auto low_pass = [&](double hertz, double offset) {
            const double cutoff = hertz / sample_rate;
            return offset == 0.0 ? 2.0 * cutoff : std::sin(2.0 * pi * cutoff * offset) / (pi * offset);
        };
        taps_.assign(order + 1, 0.0F);
        for (std::size_t n = 0; n <= order; ++n) {
            const double offset = static_cast<double>(n) - middle;
            const double ideal = low_pass(53000.0, offset) - low_pass(21000.0, offset) + low_pass(17000.0, offset);
            taps_[n] = static_cast<float>(ideal * kaiser_window(offset / middle, beta));
        }
    }

    float ceiling_ = 1.0F;
    float drive_ = 1.0F;
    std::vector<float> taps_;
    Stage stages_[kStages];
    std::uint64_t clipped_ = 0;
};

}  // namespace nexuswave::dsp
