// NEXUSWAVE-AUDIO-DSP - host tests of the treble limiter, the composite clipper, the multiplex power and the true peak.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "audio_processor.hpp"
#include "check.hpp"
#include "mpx_generator.hpp"
#include "processor_profile.hpp"

using namespace nexuswave::dsp;

namespace {

constexpr double kPi = 3.14159265358979323846;

double db(double ratio) { return 20.0 * std::log10(ratio); }

// Uniform noise, the same on every run.
float noise(std::uint32_t& state) {
    state = state * 1664525U + 1013904223U;
    return static_cast<float>((state >> 8) / 8388608.0 - 1.0);
}

void the_treble_limiter_keeps_every_channel_within_full_scale() {
    for (const double rate : {128000.0, 192000.0, 768000.0}) {
        for (const double tau : {50.0, 75.0}) {
            HfLimiterConfig config;
            config.enabled = true;
            HfLimiter limiter;
            limiter.configure(config, rate);
            PreEmphasis left_emphasis;
            PreEmphasis right_emphasis;
            left_emphasis.configure(tau, rate);
            right_emphasis.configure(tau, rate);
            std::uint32_t state = 7;
            float highest = 0.0F;
            for (int i = 0; i < 200000; ++i) {
                const float left = noise(state);
                const float right = i % 5000 < 10 ? 1.0F : 0.0F;
                float out_left = 0.0F;
                float out_right = 0.0F;
                limiter.process(left, right, left_emphasis.process(left), right_emphasis.process(right), out_left, out_right);
                highest = std::max({highest, std::fabs(out_left), std::fabs(out_right)});
            }
            CHECK(highest <= 1.00001F);
            CHECK(limiter.reduced_samples() > 0);
            CHECK(limiter.lowest_share() < 0.5F);
        }
    }
}

void the_treble_limiter_leaves_a_quiet_signal_alone() {
    HfLimiterConfig config;
    HfLimiter limiter;
    limiter.configure(config, 192000.0);
    PreEmphasis emphasis;
    PreEmphasis reference;
    emphasis.configure(50.0, 192000.0);
    reference.configure(50.0, 192000.0);
    std::vector<float> wanted;
    float worst = 0.0F;
    for (std::size_t i = 0; i < 20000; ++i) {
        const float input = static_cast<float>(0.2 * std::sin(2.0 * kPi * 7000.0 * static_cast<double>(i) / 192000.0));
        wanted.push_back(reference.process(input));
        const float emphasised = emphasis.process(input);
        float left = 0.0F;
        float right = 0.0F;
        limiter.process(input, input, emphasised, emphasised, left, right);
        if (i >= limiter.delay()) {
            worst = std::max(worst, std::fabs(left - wanted[i - limiter.delay()]));
        }
    }
    CHECK(worst < 1.0e-6F);
    CHECK(limiter.reduced_samples() == 0);
    CHECK(limiter.delay() == 384);
}

// Drives the power limiter at a low rate (blocks of 100 samples) and measures every window of 60 s on its output.
struct PowerRun {
    double highest_window_dbr = -200.0;
    double last_window_dbr = -200.0;
    float lowest_gain = 1.0F;
};

PowerRun power_run(float limit_dbr, const std::vector<std::pair<double, double>>& seconds_and_level) {
    constexpr std::uint32_t rate = 1000;
    PowerLimitConfig config;
    config.enabled = true;
    config.limit_dbr = limit_dbr;
    MpxPowerLimiter limiter;
    limiter.configure(config, rate);
    std::vector<double> blocks;
    double current = 0.0;
    std::uint64_t n = 0;
    for (const auto& part : seconds_and_level) {
        for (std::uint64_t i = 0; i < static_cast<std::uint64_t>(part.first * rate); ++i, ++n) {
            const float audio = static_cast<float>(part.second * std::sin(2.0 * kPi * 37.0 * static_cast<double>(n) / rate));
            const float side = static_cast<float>(0.09 * std::sin(2.0 * kPi * 190.0 * static_cast<double>(n) / rate));
            float side_out = 0.0F;
            const float out = limiter.process(audio, side, side_out) + side_out;
            current += static_cast<double>(out) * out;
            if (n % 100 == 99) {
                blocks.push_back(current);
                current = 0.0;
            }
        }
    }
    PowerRun run;
    double window = 0.0;
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        window += blocks[i];
        if (i >= 600) {
            window -= blocks[i - 600];
        }
        if (i >= 599) {
            run.last_window_dbr = mpx_power_to_dbr(window / 60000.0);
            run.highest_window_dbr = std::max(run.highest_window_dbr, run.last_window_dbr);
        }
    }
    run.lowest_gain = limiter.lowest_gain();
    return run;
}

void the_power_limit_holds_in_every_window_of_a_minute() {
    for (const float limit : {-3.0F, 0.0F, 3.0F}) {
        const PowerRun steady = power_run(limit, {{200.0, 0.85}});
        CHECK(steady.highest_window_dbr <= limit + 0.001);
        CHECK(steady.last_window_dbr >= limit - 0.3);  // and it uses what it is allowed
        std::printf("MEASURED power_limit %+.0f dBr, steady: highest window %.3f dBr\n", limit, steady.highest_window_dbr);
    }
    // Quiet, loud, silence, loud again, and short bursts.
    const PowerRun steps = power_run(0.0F, {{70.0, 0.05}, {90.0, 0.88}, {30.0, 0.0}, {90.0, 0.88}, {1.0, 0.0}, {2.0, 0.88}, {80.0, 0.3}, {90.0, 0.88}});
    CHECK(steps.highest_window_dbr <= 0.001);
    std::printf("MEASURED power_limit steps: highest window %.3f dBr\n", steps.highest_window_dbr);
}

void the_power_limit_does_not_touch_a_quiet_signal() {
    const PowerRun quiet = power_run(0.0F, {{120.0, 0.2}});
    CHECK(quiet.lowest_gain == 1.0F);
}

void the_meter_reads_the_reference_as_zero() {
    MpxPowerMeter meter;
    meter.configure(192000);
    CHECK(meter.dbr() == kMpxPowerSilenceDbr);
    for (int i = 0; i < 192000 * 2; ++i) {
        meter.add(static_cast<float>(19.0 / 75.0 * std::sin(2.0 * kPi * 1000.0 * i / 192000.0)));
    }
    CHECK(std::fabs(meter.dbr()) < 0.001);
    CHECK(std::fabs(meter.seconds() - 2.0) < 0.001);
}

void the_window_of_the_meter_is_a_minute() {
    MpxPowerMeter meter;
    meter.configure(1000);
    for (int i = 0; i < 60000; ++i) {
        meter.add(0.5F);
    }
    for (int i = 0; i < 30000; ++i) {
        meter.add(0.0F);
    }
    CHECK(std::fabs(meter.dbr() - mpx_power_to_dbr(0.125)) < 0.001);
    CHECK(std::fabs(meter.seconds() - 60.0) < 0.001);
}

void the_clipper_passes_a_quiet_signal_and_counts_nothing() {
    CompositeClipper clipper;
    ClipperConfig config;
    config.drive_db = 0.0F;
    clipper.configure(config, 0.88F, 192000.0);
    std::vector<float> in;
    float worst = 0.0F;
    for (std::size_t i = 0; i < 20000; ++i) {
        in.push_back(static_cast<float>(0.5 * std::sin(2.0 * kPi * 38000.0 * static_cast<double>(i) / 192000.0 + 0.3)));
        float side = 0.0F;
        const float out = clipper.process(in[i], in[i], side);
        if (i >= clipper.delay() * 2) {
            worst = std::max({worst, std::fabs(out - in[i - clipper.delay()]), std::fabs(side - in[i - clipper.delay()])});
        }
    }
    CHECK(worst < 1.0e-6F);
    CHECK(clipper.clipped_samples() == 0);
}

void settings_out_of_range_are_refused() {
    MpxGenerator generator;
    MpxConfig config;
    config.hf_limiter.attack_ms = 0.1F;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.hf_limiter.release_ms = 600.0F;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.clipper.drive_db = 6.5F;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.power_limit.limit_dbr = -4.0F;
    CHECK(!generator.configure(config));
    config.power_limit.limit_dbr = std::nanf("");
    CHECK(!generator.configure(config));
}

void the_delay_adds_up() {
    MpxGenerator generator;
    const std::size_t plain = generator.audio_delay();
    MpxConfig config;
    config.hf_limiter.enabled = true;
    config.clipper.enabled = true;
    config.limiter.enabled = true;
    config.power_limit.enabled = true;
    CHECK(generator.configure(config));
    CompositeClipper clipper;
    clipper.configure(config.clipper, 0.88F, 192000.0);
    CHECK(generator.audio_delay() == plain + 384 + clipper.delay() + 192 + 19200);
}

// The highest value of a signal between its samples, worked out apart from the detector: 64 points per sample, a long
// Hann-windowed sinc.
double between_samples(const std::vector<StereoFrame>& frames, std::size_t first) {
    double highest = 0.0;
    constexpr int reach = 64;
    for (std::size_t n = first; n + reach < frames.size(); ++n) {
        if (std::fabs(frames[n].left) < 0.4F && std::fabs(frames[n + 1].left) < 0.4F) {
            continue;
        }
        for (int point = 0; point < 64; ++point) {
            double sum = 0.0;
            for (int k = -reach + 1; k <= reach; ++k) {
                const double offset = static_cast<double>(point) / 64.0 - k;
                const double sinc = offset == 0.0 ? 1.0 : std::sin(kPi * offset) / (kPi * offset);
                sum += frames[n + static_cast<std::size_t>(k + reach) - reach].left * sinc * (0.5 + 0.5 * std::cos(kPi * offset / (reach + 1)));
            }
            highest = std::max(highest, std::fabs(sum));
        }
    }
    return highest;
}

double true_peak_of_the_processor(bool true_peak, const std::vector<StereoFrame>& in) {
    ProcessorSettings settings;
    settings.true_peak = true_peak;
    AudioProcessor processor;
    CHECK(processor.configure(settings, 48000));
    std::vector<StereoFrame> out(in.size());
    processor.process(in.data(), out.data(), in.size());
    return db(between_samples(out, 4800));
}

void the_true_peak_limiter_holds_between_the_samples() {
    // The worst case of a sine: a quarter of the sample rate, sampled 45 degrees away from its peaks.
    std::vector<StereoFrame> quarter(12000);
    for (std::size_t i = 0; i < quarter.size(); ++i) {
        const float value = static_cast<float>(std::sin(kPi / 2.0 * static_cast<double>(i) + kPi / 4.0));
        quarter[i] = StereoFrame{value, value};
    }
    // Noise kept under 16 kHz, loud.
    std::vector<StereoFrame> loud(24000);
    AudioLowPass pass;
    pass.configure(48000.0);
    std::uint32_t state = 3;
    for (StereoFrame& frame : loud) {
        const float value = 2.0F * pass.process(noise(state));
        frame = StereoFrame{value, value};
    }
    for (const auto* signal : {&quarter, &loud}) {
        const double without = true_peak_of_the_processor(false, *signal);
        const double with = true_peak_of_the_processor(true, *signal);
        std::printf("MEASURED true_peak %s: ceiling -1 dB, sample limiter %.3f dB, true peak limiter %.3f dB\n",
                    signal == &quarter ? "quarter-rate sine" : "noise under 15 kHz", without, with);
        CHECK(without > -0.5);
        CHECK(with <= -0.9);
        CHECK(with >= -1.6);
    }
}

void the_true_peak_switch_is_kept_in_a_profile_and_adds_its_delay() {
    AudioProcessor processor;
    const std::size_t plain = processor.delay();
    ProcessorProfile profile;
    CHECK(built_in_profile("safe", profile));
    CHECK(!profile.settings.true_peak);
    CHECK(profile_from_text("NXPROC 1\nname = tp\ntrue_peak = on\nend\n", profile));
    CHECK(profile.settings.true_peak);
    CHECK(processor.configure(profile.settings, 48000));
    CHECK(processor.delay() == plain + TruePeakDetector::kDelay);
    std::string text;
    CHECK(profile_to_text(profile, text));
    CHECK(text.find("true_peak = on\n") != std::string::npos);
}

}  // namespace

int main() {
    the_treble_limiter_keeps_every_channel_within_full_scale();
    the_treble_limiter_leaves_a_quiet_signal_alone();
    the_power_limit_holds_in_every_window_of_a_minute();
    the_power_limit_does_not_touch_a_quiet_signal();
    the_meter_reads_the_reference_as_zero();
    the_window_of_the_meter_is_a_minute();
    the_clipper_passes_a_quiet_signal_and_counts_nothing();
    settings_out_of_range_are_refused();
    the_delay_adds_up();
    the_true_peak_limiter_holds_between_the_samples();
    the_true_peak_switch_is_kept_in_a_profile_and_adds_its_delay();
    return check_result();
}
