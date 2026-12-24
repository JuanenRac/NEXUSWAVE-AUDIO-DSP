// NEXUSWAVE-AUDIO-DSP - tests of the clock, the filters, the generator and the audio source interface.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <limits>
#include <vector>

#include "../core/mpx_generator.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static const double kPi = 3.14159265358979323846;

// Amplitude that comes out of a block for a full-scale-relative tone, once it has settled.
template <typename Block>
static double gain_at(Block& block, double frequency, double rate) {
    double peak = 0.0;
    for (int i = 0; i < 20000; ++i) {
        const double input = 0.1 * std::sin(2.0 * kPi * frequency * i / rate);
        const double output = block.process(static_cast<float>(input));
        if (i > 2000 && std::fabs(output) > peak) {
            peak = std::fabs(output);
        }
    }
    return peak / 0.1;
}

static double decibels(double gain) { return 20.0 * std::log10(gain); }

static void test_clock() {
    PilotClock clock(192000);
    int bits = 0;
    for (int i = 0; i < 192000 * 10; ++i) {
        bits += clock.advance() ? 1 : 0;
    }
    // 10 s of samples are 190000 pilot cycles, exactly 11875 RDS bits, and the phase is back at zero.
    CHECK(bits == 11875);
    CHECK(clock.phase() == 0.0);
    CHECK(clock.bit_position() == 0.0);
}

static void test_pre_emphasis() {
    PreEmphasis off;
    off.configure(0.0, 192000.0);
    CHECK(off.process(0.25F) == 0.25F);
    CHECK(off.process(-0.5F) == -0.5F);
    for (const double tau : {50.0, 75.0}) {
        for (const double frequency : {400.0, 3000.0, 10000.0, 15000.0}) {
            PreEmphasis emphasis;
            emphasis.configure(tau, 192000.0);
            const double analog = std::sqrt(1.0 + std::pow(2.0 * kPi * frequency * tau * 1.0e-6, 2.0));
            CHECK(std::fabs(decibels(gain_at(emphasis, frequency, 192000.0)) - decibels(analog)) < 0.2);
        }
    }
}

static void test_low_pass() {
    for (const double rate : {192000.0, 228000.0}) {
        for (const double frequency : {50.0, 1000.0, 10000.0, 15000.0}) {
            AudioLowPass filter;
            filter.configure(rate);
            CHECK(std::fabs(decibels(gain_at(filter, frequency, rate))) < 0.05);
        }
        for (const double frequency : {19000.0, 23000.0, 38000.0, 57000.0}) {
            AudioLowPass filter;
            filter.configure(rate);
            CHECK(decibels(gain_at(filter, frequency, rate)) < -65.0);
        }
    }
}

static void test_configuration() {
    MpxGenerator generator;
    CHECK(generator.configure(MpxConfig{}));
    MpxConfig config;
    config.sample_rate = 96000;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.pre_emphasis_us = 60.0;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.pilot_level = 0.2F;
    CHECK(!generator.configure(config));
    config = MpxConfig{};
    config.rds_level = 0.2F;
    CHECK(!generator.configure(config));
    CHECK(generator.config().sample_rate == 192000);
    CHECK(std::fabs(generator.audio_gain() - (1.0F - 0.09F - 2.0F / 75.0F)) < 1.0e-6F);
    config = MpxConfig{};
    config.stereo = false;
    config.rds = false;
    CHECK(generator.configure(config));
    CHECK(generator.audio_gain() == 1.0F);
}

static void test_mono_has_no_pilot_and_silence_stays_silent() {
    MpxGenerator generator;
    MpxConfig config;
    config.stereo = false;
    config.rds = false;
    CHECK(generator.configure(config));
    for (int i = 0; i < 5000; ++i) {
        CHECK(generator.sample(0.0F, 0.0F) == 0.0F);
    }
}

static RdsConfig programme(const char* name, const char* text) {
    RdsConfig config;
    config.pi = 0xE123;
    config.ps = name;
    config.radio_text = text;
    return config;
}

static void test_levels_stay_inside_full_scale() {
    MpxGenerator generator;
    MpxConfig config;
    config.pre_emphasis_us = 75.0;
    CHECK(generator.configure(config));
    CHECK(generator.rds().set_config(programme("", "Level test")).empty());
    for (int i = 0; i < 100000; ++i) {
        const float tone = static_cast<float>(std::sin(2.0 * kPi * 12000.0 * i / 192000.0));
        const float output = generator.sample(tone, -tone);
        CHECK(output <= 1.0F && output >= -1.0F);
    }
    // 12 kHz at full scale with 75 us is far above full scale: the limit before the filter must have worked.
    CHECK(generator.counters().audio_clipped > 0);
    CHECK(generator.counters().samples == 100000);
}

static void test_invalid_samples_are_silence() {
    MpxGenerator generator;
    for (int i = 0; i < 1000; ++i) {
        const float output = generator.sample(std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity());
        CHECK(std::isfinite(output));
    }
    CHECK(generator.counters().invalid_input == 2000);
}

namespace {

class ShortSource : public AudioSource {
public:
    ShortSource(std::uint32_t rate, std::size_t available) : rate_(rate), available_(available) {}
    std::uint32_t sample_rate() const override { return rate_; }
    std::size_t read(StereoFrame* frames, std::size_t count) override {
        const std::size_t given = count < available_ ? count : available_;
        for (std::size_t i = 0; i < given; ++i) {
            frames[i] = StereoFrame{0.5F, 0.5F};
        }
        available_ -= given;
        return given;
    }

private:
    std::uint32_t rate_;
    std::size_t available_;
};

}  // namespace

static void test_source_interface() {
    MpxGenerator generator;
    std::vector<float> composite(1000, 2.0F);
    ShortSource wrong_rate(48000, 1000);
    CHECK(!generator.render(wrong_rate, composite.data(), composite.size()));
    CHECK(composite[0] == 2.0F);
    ShortSource source(192000, 300);
    CHECK(generator.render(source, composite.data(), composite.size()));
    CHECK(generator.counters().underrun == 700);
    CHECK(generator.counters().samples == 1000);
    for (const float value : composite) {
        CHECK(value <= 1.0F && value >= -1.0F);
    }
    // After the underrun the pilot is still on air.
    float highest = 0.0F;
    for (std::size_t i = 800; i < 1000; ++i) {
        highest = std::fabs(composite[i]) > highest ? std::fabs(composite[i]) : highest;
    }
    CHECK(highest > 0.07F);
}

// What a silent stereo generator sends besides its pilot, in the samples [from, to) counted from the last one generated.
static double beside_the_pilot(MpxGenerator& generator, int from, int to) {
    double highest = 0.0;
    for (int i = from; i < to; ++i) {
        const double pilot = generator.config().pilot_level * std::sin(2.0 * kPi * 19000.0 * i / 192000.0);
        const double rest = std::fabs(generator.sample(0.0F, 0.0F) - pilot);
        highest = rest > highest ? rest : highest;
    }
    return highest;
}

static void test_rds_waits_for_the_programme_identification() {
    MpxGenerator generator;
    // Settings without a programme identification are refused.
    RdsConfig unnamed = programme("NEXUS", "No identification yet");
    unnamed.pi = 0;
    CHECK(!generator.rds().set_config(unnamed).empty());
    CHECK(beside_the_pilot(generator, 0, 5000) < 1.0e-6);

    // From the sample that follows the identification, part way through a bit period.
    CHECK(generator.rds().set_config(programme("NEXUS", "No identification yet")).empty());
    // The shaped symbol takes a few bit periods to reach its level.
    CHECK(beside_the_pilot(generator, 5000, 5000 + 6 * 162) > 0.02);
    beside_the_pilot(generator, 5000 + 6 * 162, 10000);

    // Taken away, it goes quiet within a few bit periods of 162 samples each.
    generator.rds().clear();
    beside_the_pilot(generator, 10000, 10000 + 11 * 162);
    CHECK(beside_the_pilot(generator, 10000 + 11 * 162, 20000) < 1.0e-6);
}

static void test_rds_starts_with_the_first_sample_when_the_data_is_there() {
    MpxGenerator generator;
    CHECK(generator.rds().set_config(programme("NEXUS", "No identification yet")).empty());
    // The shaped symbol takes a few bit periods to reach its level.
    CHECK(beside_the_pilot(generator, 0, 6 * 162) > 0.02);
}

static void test_bessel_and_window_values() {
    CHECK(bessel_i0(0.0) == 1.0);
    CHECK(std::fabs(bessel_i0(1.0) - 1.2660658777520083) < 1.0e-12);
    CHECK(std::fabs(bessel_i0(2.0) - 2.2795853023360673) < 1.0e-12);
    CHECK(bessel_i0(3.5) == bessel_i0(-3.5));
    const double beta = 6.0;
    CHECK(kaiser_window(0.0, beta) == 1.0);
    CHECK(std::fabs(kaiser_window(1.0, beta) - 1.0 / bessel_i0(beta)) < 1.0e-15);
    CHECK(kaiser_window(0.3, beta) == kaiser_window(-0.3, beta));
    // Outside the window the square root is held at zero instead of becoming a not-a-number.
    CHECK(kaiser_window(2.0, beta) == kaiser_window(1.0, beta));
    CHECK(kaiser_window(-7.5, beta) == kaiser_window(1.0, beta));
    double previous = 1.0;
    for (int i = 1; i <= 20; ++i) {
        const double value = kaiser_window(i / 20.0, beta);
        CHECK(value < previous && value > 0.0);
        previous = value;
    }
}

static void test_window_shape_and_order() {
    CHECK(kaiser_beta(8.7) == 0.0);
    CHECK(std::fabs(kaiser_beta(70.0) - 6.75526) < 1.0e-9);
    // (70 - 7.95) / (2.285 * 0.1309) is 207.45, so 208 taps beyond the first; already even.
    CHECK(kaiser_order(70.0, 2.0 * kPi * 4000.0 / 192000.0) == 208);
    // (70 - 7.95) / (2.285 * 0.3) is 90.5, which rounds up to the odd 91 and is made even.
    CHECK(kaiser_order(70.0, 0.3) == 92);
    for (const double transition : {0.05, 0.1, 0.2, 0.4, 0.8}) {
        const std::size_t order = kaiser_order(70.0, transition);
        CHECK(order > 0 && order % 2 == 0);
    }
}

static void test_clock_at_other_rates() {
    // 96000 samples at 48000 Hz are 38000 pilot cycles, exactly 2375 RDS bits.
    PilotClock clock(48000);
    int bits = 0;
    for (int i = 0; i < 96000; ++i) {
        bits += clock.advance() ? 1 : 0;
    }
    CHECK(bits == 2375);
    CHECK(clock.phase() == 0.0);
    CHECK(clock.bit_position() == 0.0);
    // At exactly twice the pilot frequency one sample is half a cycle.
    PilotClock twice(38000);
    CHECK(!twice.advance());
    CHECK(std::fabs(twice.phase() - kPi) < 1.0e-12);
    CHECK(!twice.advance());
    CHECK(twice.phase() == 0.0);
    // The first sample at 192000 Hz is 19000 / 192000 of a cycle and a sixteenth of that of a bit.
    PilotClock first(192000);
    CHECK(!first.advance());
    CHECK(std::fabs(first.phase() - 2.0 * kPi * 19000.0 / 192000.0) < 1.0e-12);
    CHECK(std::fabs(first.bit_position() - (19000.0 / 192000.0) / 16.0) < 1.0e-12);
}

static void test_clock_positions_stay_in_range() {
    PilotClock clock(44100);
    for (int i = 0; i < 200000; ++i) {
        clock.advance();
        CHECK(clock.phase() >= 0.0 && clock.phase() < 2.0 * kPi);
        CHECK(clock.bit_position() >= 0.0 && clock.bit_position() < 1.0);
    }
}
int main() {
    test_rds_waits_for_the_programme_identification();
    test_rds_starts_with_the_first_sample_when_the_data_is_there();
    test_clock();
    test_pre_emphasis();
    test_low_pass();
    test_configuration();
    test_mono_has_no_pilot_and_silence_stays_silent();
    test_levels_stay_inside_full_scale();
    test_invalid_samples_are_silence();
    test_source_interface();
    test_bessel_and_window_values();
    test_window_shape_and_order();
    test_clock_at_other_rates();
    test_clock_positions_stay_in_range();
    return check_result();
}
