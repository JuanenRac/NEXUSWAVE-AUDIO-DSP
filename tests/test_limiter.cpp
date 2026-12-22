// NEXUSWAVE-AUDIO-DSP - tests of the peak limiter of the audio part of the composite.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "../core/mpx_generator.hpp"
#include "../core/peak_limiter.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static const double kPi = 3.14159265358979323846;

// Small linear congruential generator, so that the runs are the same everywhere.
static float noise(std::uint32_t& state) {
    state = state * 1664525U + 1013904223U;
    return static_cast<float>(state >> 8) / static_cast<float>(1U << 23) - 1.0F;
}

static void test_configuration_is_checked() {
    LimiterConfig config;
    CHECK(!config.enabled);
    CHECK(limiter_config_is_valid(config));
    config.ceiling = 0.4F;
    CHECK(!limiter_config_is_valid(config));
    config = LimiterConfig{};
    config.ceiling = 1.01F;
    CHECK(!limiter_config_is_valid(config));
    config = LimiterConfig{};
    config.attack_ms = 0.1F;
    CHECK(!limiter_config_is_valid(config));
    config.attack_ms = 6.0F;
    CHECK(!limiter_config_is_valid(config));
    config = LimiterConfig{};
    config.release_ms = 5.0F;
    CHECK(!limiter_config_is_valid(config));
    config.release_ms = 2000.0F;
    CHECK(!limiter_config_is_valid(config));
    MpxGenerator generator;
    MpxConfig mpx;
    mpx.limiter.enabled = true;
    CHECK(generator.configure(mpx));
    CHECK(generator.audio_delay() > 0);
    mpx.limiter.release_ms = 5.0F;
    CHECK(!generator.configure(mpx));
    CHECK(generator.config().limiter.release_ms == 50.0F);
}

static void test_the_ceiling_is_a_promise() {
    for (const double rate : {128000.0, 192000.0, 228000.0, 768000.0}) {
        for (const float ceiling : {0.5F, 0.8F, 1.0F}) {
            for (const float attack : {0.2F, 1.0F, 5.0F}) {
                LimiterConfig config;
                config.enabled = true;
                config.ceiling = ceiling;
                config.attack_ms = attack;
                config.release_ms = 20.0F;
                PeakLimiter limiter;
                limiter.configure(config, 0.8F, rate);
                std::uint32_t state = 12345U;
                float highest = 0.0F;
                for (int i = 0; i < 40000; ++i) {
                    // Noise and a burst of a loud tone every 10000 samples.
                    const float burst = (i / 5000) % 2 == 0 ? 3.0F : 0.2F;
                    const float input = burst * noise(state) + (i % 777 == 0 ? 5.0F : 0.0F);
                    float side = 0.0F;
                    const float output = limiter.process(input, 0.0F, side);
                    highest = std::fabs(output) > highest ? std::fabs(output) : highest;
                }
                CHECK(highest <= 0.8F * ceiling);
                CHECK(highest > 0.8F * ceiling * 0.5F);
                CHECK(limiter.clipped_samples() == 0);
                CHECK(limiter.reduced_samples() > 0);
            }
        }
    }
}

static void test_below_the_ceiling_nothing_changes() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    const std::size_t delay = limiter.delay();
    CHECK(delay == 192);
    std::vector<float> input;
    std::vector<float> output;
    std::uint32_t state = 7U;
    for (int i = 0; i < 5000; ++i) {
        input.push_back(0.9F * noise(state));
        float side = 0.0F;
        output.push_back(limiter.process(input.back(), 0.25F * input.back(), side));
        if (i >= static_cast<int>(delay)) {
            CHECK(side == 0.25F * input[static_cast<std::size_t>(i) - delay]);
        }
    }
    for (std::size_t i = delay; i < output.size(); ++i) {
        CHECK(output[i] == input[i - delay]);
    }
    CHECK(limiter.reduced_samples() == 0);
    CHECK(limiter.lowest_gain() == 1.0F);
}

static void test_the_gain_falls_before_the_peak_and_comes_back() {
    LimiterConfig config;
    config.enabled = true;
    config.attack_ms = 1.0F;
    config.release_ms = 10.0F;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    float side = 0.0F;
    std::vector<float> output;
    // 0.5 for a while, then 2.0 for 3000 samples, then 0.1.
    for (int i = 0; i < 3000; ++i) {
        output.push_back(limiter.process(0.5F, 0.0F, side));
    }
    for (int i = 0; i < 3000; ++i) {
        output.push_back(limiter.process(2.0F, 0.0F, side));
    }
    for (int i = 0; i < 30000; ++i) {
        output.push_back(limiter.process(0.1F, 0.0F, side));
    }
    for (const float value : output) {
        CHECK(std::fabs(value) <= 1.0F);
    }
    // The loud part holds the ceiling, not much below it.
    CHECK(output[5800] > 0.99F);
    CHECK(output[5800] <= 1.0F);
    // The 0.5 before it was reduced only in the last samples before the loud part reached the output (a ramp, not a step).
    CHECK(output[2000] == 0.5F);
    // Ten release periods later the quiet signal is back at its level.
    CHECK(std::fabs(output[output.size() - 1] - 0.1F) < 1.0e-4F);
    CHECK(limiter.lowest_gain() > 0.49F && limiter.lowest_gain() < 0.51F);
}

static MpxConfig with_limiter(bool on) {
    MpxConfig config;
    config.limiter.enabled = on;
    return config;
}

static RdsIdentity identity() {
    RdsIdentity value;
    value.pi = 0xE123;
    return value;
}

// Output of a generator for a number of samples of a tone on each channel.
static std::vector<float> run(MpxGenerator& generator, int count, double left_hz, double left, double right_hz, double right) {
    std::vector<float> output;
    for (int i = 0; i < count; ++i) {
        const float l = static_cast<float>(left * std::sin(2.0 * kPi * left_hz * i / 192000.0));
        const float r = static_cast<float>(right * std::sin(2.0 * kPi * right_hz * i / 192000.0));
        output.push_back(generator.sample(l, r));
    }
    return output;
}

static void test_quiet_audio_is_the_same_signal_delayed() {
    MpxGenerator off;
    MpxGenerator on;
    CHECK(off.configure(with_limiter(false)));
    CHECK(on.configure(with_limiter(true)));
    CHECK(off.rds().set_identity(identity()));
    CHECK(on.rds().set_identity(identity()));
    off.rds().set_radiotext("Level test");
    on.rds().set_radiotext("Level test");
    const std::size_t delay = on.audio_delay() - off.audio_delay();
    CHECK(delay == 192);
    const std::vector<float> plain = run(off, 30000, 1000.0, 0.3, 7000.0, 0.2);
    const std::vector<float> limited = run(on, 30000, 1000.0, 0.3, 7000.0, 0.2);
    for (std::size_t i = delay; i < limited.size(); ++i) {
        CHECK(limited[i] == plain[i - delay]);
    }
    CHECK(on.counters().limiter_reduced == 0);
}

static void test_loud_audio_never_passes_75_khz_and_leaves_the_pilot_and_the_rds_alone() {
    for (const double tau : {0.0, 50.0, 75.0}) {
        MpxConfig config = with_limiter(true);
        config.pre_emphasis_us = tau;
        MpxGenerator loud;
        MpxGenerator silent;
        CHECK(loud.configure(config));
        CHECK(silent.configure(config));
        CHECK(loud.rds().set_identity(identity()));
        CHECK(silent.rds().set_identity(identity()));
        loud.rds().set_ps("NEXUS FM");
        silent.rds().set_ps("NEXUS FM");
        const std::vector<float> with_audio = run(loud, 60000, 15000.0, 1.0, 400.0, -1.0);
        const std::vector<float> without = run(silent, 60000, 15000.0, 0.0, 400.0, 0.0);
        const float share = loud.audio_gain();
        float highest = 0.0F;
        float lowest_total = 0.0F;
        for (std::size_t i = 0; i < with_audio.size(); ++i) {
            CHECK(with_audio[i] <= 1.0F && with_audio[i] >= -1.0F);
            highest = std::fabs(with_audio[i]) > highest ? std::fabs(with_audio[i]) : highest;
            // What is left after taking out the pilot and the RDS (the same generator with no audio) is the audio, inside its share.
            CHECK(std::fabs(with_audio[i] - without[i]) <= share + 1.0e-6F);
            lowest_total = std::fabs(without[i]) > lowest_total ? std::fabs(without[i]) : lowest_total;
        }
        CHECK(lowest_total > 0.08F);
        // The limiter did the work, not the clip behind it.
        CHECK(loud.counters().audio_limited == 0);
        CHECK(loud.counters().limiter_clipped == 0);
        if (tau > 0.0) {
            // With no pre-emphasis a full-scale input stays inside the share by itself; with it, the peaks need the limiter.
            CHECK(loud.counters().limiter_reduced > 0);
            CHECK(loud.counters().limiter_lowest_gain < 1.0F);
            CHECK(loud.counters().peak > 1.0F);
        }
        CHECK(highest <= 1.0F);
        // The generator without audio is the one without the limiter, delayed: pilot and RDS keep their level.
        MpxGenerator plain;
        MpxConfig plain_config = config;
        plain_config.limiter.enabled = false;
        CHECK(plain.configure(plain_config));
        CHECK(plain.rds().set_identity(identity()));
        plain.rds().set_ps("NEXUS FM");
        const std::vector<float> reference = run(plain, 60000, 15000.0, 0.0, 400.0, 0.0);
        for (std::size_t i = 192; i < without.size(); ++i) {
            CHECK(without[i] == reference[i - 192]);
        }
    }
}

static void test_mono_and_a_new_configuration() {
    MpxConfig config = with_limiter(true);
    config.stereo = false;
    config.rds = false;
    config.limiter.ceiling = 0.5F;
    MpxGenerator generator;
    CHECK(generator.configure(config));
    const std::vector<float> output = run(generator, 20000, 1000.0, 1.0, 1000.0, 1.0);
    for (const float value : output) {
        CHECK(std::fabs(value) <= 0.5F);
    }
    // Configuring again starts clean: the counters and the delay line are back to zero.
    CHECK(generator.configure(config));
    CHECK(generator.counters().limiter_reduced == 0);
    CHECK(generator.sample(0.0F, 0.0F) == 0.0F);
}

static void test_limits_of_the_configuration_are_inclusive() {
    LimiterConfig config;
    for (const float ceiling : {0.5F, 1.0F}) {
        config.ceiling = ceiling;
        CHECK(limiter_config_is_valid(config));
    }
    config = LimiterConfig{};
    for (const float attack : {0.2F, 5.0F}) {
        config.attack_ms = attack;
        CHECK(limiter_config_is_valid(config));
    }
    config = LimiterConfig{};
    for (const float release : {10.0F, 1000.0F}) {
        config.release_ms = release;
        CHECK(limiter_config_is_valid(config));
    }
}

static void test_not_a_number_is_refused() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    LimiterConfig config;
    config.ceiling = nan;
    CHECK(!limiter_config_is_valid(config));
    config = LimiterConfig{};
    config.attack_ms = nan;
    CHECK(!limiter_config_is_valid(config));
    config = LimiterConfig{};
    config.release_ms = nan;
    CHECK(!limiter_config_is_valid(config));
}

static void test_delay_follows_the_attack_time() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    config.attack_ms = 1.0F;
    limiter.configure(config, 1.0F, 192000.0);
    CHECK(limiter.delay() == 192);
    config.attack_ms = 0.2F;
    limiter.configure(config, 1.0F, 128000.0);
    CHECK(limiter.delay() == 26);  // 25.6 samples, rounded
    limiter.configure(config, 1.0F, 192000.0);
    CHECK(limiter.delay() == 38);  // 38.4 samples, rounded
    config.attack_ms = 5.0F;
    limiter.configure(config, 1.0F, 228000.0);
    CHECK(limiter.delay() == 1140);
    config.attack_ms = 1.0F;
    limiter.configure(config, 1.0F, 100.0);  // a tenth of a sample: never less than one
    CHECK(limiter.delay() == 1);
}

static void test_silence_stays_silence() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    for (int i = 0; i < 2000; ++i) {
        float side = 1.0F;
        CHECK(limiter.process(0.0F, 0.0F, side) == 0.0F);
        CHECK(side == 0.0F);
    }
    CHECK(limiter.reduced_samples() == 0);
    CHECK(limiter.clipped_samples() == 0);
    CHECK(limiter.lowest_gain() == 1.0F);
}

static void test_negative_peaks_are_limited_like_positive_ones() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter positive;
    PeakLimiter negative;
    positive.configure(config, 1.0F, 192000.0);
    negative.configure(config, 1.0F, 192000.0);
    for (int i = 0; i < 5000; ++i) {
        float side = 0.0F;
        const float up = positive.process(i < 1000 ? 0.25F : 2.0F, 0.0F, side);
        const float down = negative.process(i < 1000 ? -0.25F : -2.0F, 0.0F, side);
        CHECK(down == -up);
        CHECK(std::fabs(down) <= 1.0F);
    }
    CHECK(positive.clipped_samples() == 0);
    CHECK(negative.clipped_samples() == 0);
    CHECK(positive.lowest_gain() == negative.lowest_gain());
}

static void test_a_single_spike_comes_out_at_the_ceiling() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    const std::size_t delay = limiter.delay();
    CHECK(delay == 192);
    float highest = 0.0F;
    float at_spike = 0.0F;
    for (std::size_t i = 0; i < 3000; ++i) {
        float side = 0.0F;
        const float output = limiter.process(i == 1000 ? 4.0F : 0.0F, 0.0F, side);
        highest = std::fabs(output) > highest ? std::fabs(output) : highest;
        if (i == 1000 + delay) {
            at_spike = output;
        }
    }
    CHECK(at_spike > 0.99F && at_spike <= 1.0F);  // 4.0 times a gain of 0.25
    CHECK(highest == at_spike);
    CHECK(limiter.clipped_samples() == 0);
    CHECK(limiter.reduced_samples() > 0);
}

static void test_the_configured_ceiling_is_a_share_of_the_given_one() {
    LimiterConfig config;
    config.enabled = true;
    config.ceiling = 0.5F;
    PeakLimiter limiter;
    limiter.configure(config, 0.8F, 192000.0);
    float last = 0.0F;
    for (int i = 0; i < 20000; ++i) {
        float side = 0.0F;
        last = limiter.process(2.0F, 0.0F, side);
        CHECK(last <= 0.8F * 0.5F);
    }
    CHECK(last > 0.39F);
    CHECK(limiter.clipped_samples() == 0);
}

static void test_side_signal_is_untouched_while_the_gain_is_down() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    const std::size_t delay = limiter.delay();
    std::vector<float> sent;
    for (std::size_t i = 0; i < 3000; ++i) {
        const float side_in = 0.001F * static_cast<float>(i % 100);
        sent.push_back(side_in);
        float side_out = -1.0F;
        limiter.process(3.0F, side_in, side_out);
        CHECK(side_out == (i < delay ? 0.0F : sent[i - delay]));
    }
    CHECK(limiter.lowest_gain() < 0.34F);
}

static void test_configure_again_clears_the_state() {
    LimiterConfig config;
    config.enabled = true;
    PeakLimiter limiter;
    limiter.configure(config, 1.0F, 192000.0);
    for (int i = 0; i < 3000; ++i) {
        float side = 0.0F;
        limiter.process(3.0F, 0.5F, side);
    }
    CHECK(limiter.reduced_samples() > 0);
    CHECK(limiter.lowest_gain() < 1.0F);
    limiter.configure(config, 1.0F, 192000.0);
    CHECK(limiter.reduced_samples() == 0);
    CHECK(limiter.clipped_samples() == 0);
    CHECK(limiter.lowest_gain() == 1.0F);
    float side = -1.0F;
    CHECK(limiter.process(0.5F, 0.25F, side) == 0.0F);  // the delay line starts empty
    CHECK(side == 0.0F);
}
int main() {
    test_configuration_is_checked();
    test_the_ceiling_is_a_promise();
    test_below_the_ceiling_nothing_changes();
    test_the_gain_falls_before_the_peak_and_comes_back();
    test_quiet_audio_is_the_same_signal_delayed();
    test_loud_audio_never_passes_75_khz_and_leaves_the_pilot_and_the_rds_alone();
    test_mono_and_a_new_configuration();
    test_limits_of_the_configuration_are_inclusive();
    test_not_a_number_is_refused();
    test_delay_follows_the_attack_time();
    test_silence_stays_silence();
    test_negative_peaks_are_limited_like_positive_ones();
    test_a_single_spike_comes_out_at_the_ceiling();
    test_the_configured_ceiling_is_a_share_of_the_given_one();
    test_side_signal_is_untouched_while_the_gain_is_down();
    test_configure_again_clears_the_state();
    return check_result();
}
