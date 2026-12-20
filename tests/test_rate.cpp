// NEXUSWAVE-AUDIO-DSP - tests of the sample rate conversion: accuracy, drift, block boundaries and faulty sources.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

#include "../core/mpx_generator.hpp"
#include "../core/rate_converter.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static const double kPi = 3.14159265358979323846;

namespace {

// A sine on the left and its opposite at half level on the right. It can be told to hand out little or nothing.
class Sine : public AudioSource {
public:
    Sine(std::uint32_t rate, double frequency) : rate_(rate), frequency_(frequency) {}

    std::uint32_t sample_rate() const override { return rate_; }

    std::size_t read(StereoFrame* frames, std::size_t count) override {
        std::size_t given = count < allowance ? count : allowance;
        if (largest_piece != 0) {
            // Irregular pieces, from 1 up to the largest one.
            piece_ = (piece_ * 5 + 3) % largest_piece;
            given = given < piece_ + 1 ? given : piece_ + 1;
        }
        for (std::size_t i = 0; i < given; ++i, ++at) {
            const double value = 0.5 * std::sin(2.0 * kPi * frequency_ * static_cast<double>(at % rate_) / rate_);
            frames[i] = StereoFrame{static_cast<float>(value), static_cast<float>(-0.5 * value)};
        }
        allowance -= given;
        return given;
    }

    void change_rate(std::uint32_t rate) { rate_ = rate; }

    std::size_t allowance = std::numeric_limits<std::size_t>::max();
    std::size_t largest_piece = 0;
    unsigned long long at = 0;  // frames handed out

private:
    std::uint32_t rate_;
    double frequency_;
    std::size_t piece_ = 0;
};

}  // namespace

static std::vector<StereoFrame> pull(AudioSource& source, std::size_t count, std::size_t block) {
    std::vector<StereoFrame> out(count);
    std::size_t done = 0;
    while (done < count) {
        const std::size_t wanted = count - done < block ? count - done : block;
        const std::size_t got = source.read(out.data() + done, wanted);
        CHECK(got <= wanted);
        if (got == 0) {
            break;
        }
        done += got;
    }
    CHECK(done == count);
    return out;
}

static bool same(const std::vector<StereoFrame>& a, const std::vector<StereoFrame>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].left != b[i].left || a[i].right != b[i].right) {
            return false;
        }
    }
    return true;
}

// Largest difference between the converted sine and the same sine written at the output rate, delayed by the converter.
static double worst_error(RateConvertingSource& converted, double frequency, unsigned long long first, std::size_t count) {
    const std::vector<StereoFrame> out = pull(converted, count, 4096);
    const double rate = converted.sample_rate();
    double worst = 0.0;
    for (std::size_t i = 0; i < count; ++i) {
        const unsigned long long n = first + i;
        if (static_cast<double>(n) < 3.0 * converted.delay()) {
            continue;  // the filter is still filling
        }
        // Whole seconds are taken out first: the frequencies are whole numbers, and the sine stays accurate on long runs.
        const double time = static_cast<double>(n % converted.sample_rate()) / rate - converted.delay() / rate;
        const double ideal = 0.5 * std::sin(2.0 * kPi * frequency * time);
        const double left = std::fabs(out[i].left - ideal);
        const double right = std::fabs(out[i].right + 0.5 * ideal);
        worst = left > worst ? left : worst;
        worst = right > worst ? right : worst;
    }
    return worst;
}

static void test_supported_rates() {
    RateConverter converter;
    CHECK(converter.needed(10) == 0);
    for (const std::uint32_t input : {0U, 8000U, 32000U, 176400U, 192000U}) {
        CHECK(!converter.configure(input, 192000));
    }
    CHECK(!converter.configure(48000, 44100));
    CHECK(!converter.configure(96000, 88200));
    CHECK(!converter.configure(48000, 768001));
    CHECK(converter.configure(44100, 192000));
    CHECK(converter.configure(48000, 48000));
    CHECK(converter.configure(88200, 192000));
    CHECK(converter.configure(96000, 192000));

    Sine odd(32000, 1000.0);
    RateConvertingSource refused(odd, 192000);
    CHECK(!refused.valid());
    CHECK(refused.sample_rate() == 0);
    StereoFrame frame;
    CHECK(refused.read(&frame, 1) == 0);
    MpxGenerator generator;
    float composite = 2.0F;
    CHECK(!generator.render(refused, &composite, 1));
    CHECK(composite == 2.0F);
    RateConvertingSource nowhere(odd, 0);
    CHECK(!nowhere.valid());
}

static void test_accuracy_in_the_audio_band() {
    for (const std::uint32_t input : {44100U, 48000U, 88200U, 96000U}) {
        for (const std::uint32_t output : {192000U, 228000U, 128001U, 768000U}) {
            double worst = 0.0;
            for (const double frequency : {100.0, 1000.0, 5000.0, 10000.0, 15000.0}) {
                Sine sine(input, frequency);
                RateConvertingSource converted(sine, output);
                CHECK(converted.valid());
                const double error = worst_error(converted, frequency, 0, output / 10);
                worst = error > worst ? error : worst;
            }
            std::printf("MEASURED conversion_error_%u_to_%u = %.1f dB of the tone\n", input, output, 20.0 * std::log10(worst / 0.5));
            CHECK(worst < 0.5 * 5.0e-5);
        }
    }
}

static void test_delay_and_unity_gain() {
    Sine sine(44100, 1000.0);
    RateConvertingSource converted(sine, 192000);
    CHECK(std::fabs(converted.delay() - 20.0 * 192000.0 / 44100.0) < 1.0e-9);
    RateConverter converter;
    CHECK(converter.configure(48000, 192000));
    CHECK(converter.delay() == 68.0);
    CHECK(converter.configure(96000, 192000));
    CHECK(converter.delay() == 66.0);
    CHECK(converter.configure(88200, 192000));
    CHECK(std::fabs(converter.delay() - 31.0 * 192000.0 / 88200.0) < 1.0e-9);
    CHECK(converter.configure(48000, 192000));
    const std::vector<StereoFrame> constant(400, StereoFrame{1.0F, -1.0F});
    std::vector<StereoFrame> out(1200);
    std::size_t used = 0;
    CHECK(converter.process(constant.data(), constant.size(), out.data(), out.size(), used) == out.size());
    CHECK(used == 300);  // one input frame for every four output ones
    for (std::size_t i = 200; i < out.size(); ++i) {
        CHECK(std::fabs(out[i].left - 1.0F) < 1.0e-6F && std::fabs(out[i].right + 1.0F) < 1.0e-6F);
    }
}

static void test_blocks_do_not_change_the_signal() {
    for (const std::uint32_t input : {44100U, 48000U, 88200U, 96000U}) {
        Sine whole_source(input, 997.0);
        RateConvertingSource whole(whole_source, 192000);
        const std::vector<StereoFrame> expected = pull(whole, 20000, 20000);
        for (const std::size_t block : {1U, 7U, 63U, 64U, 65U, 1000U}) {
            Sine source(input, 997.0);
            RateConvertingSource converted(source, 192000);
            CHECK(same(pull(converted, 20000, block), expected));
            CHECK(source.at == whole_source.at);
        }
        Sine dribble(input, 997.0);
        dribble.largest_piece = 11;
        RateConvertingSource converted(dribble, 192000);
        // A short answer from the source ends the read: the next one goes on where it stopped.
        CHECK(same(pull(converted, 20000, 333), expected));
    }
}

static void test_an_empty_source_loses_nothing() {
    Sine whole_source(44100, 3000.0);
    RateConvertingSource whole(whole_source, 192000);
    const std::vector<StereoFrame> expected = pull(whole, 5000, 5000);
    Sine source(44100, 3000.0);
    RateConvertingSource converted(source, 192000);
    std::vector<StereoFrame> out(5000);
    source.allowance = 100;
    const std::size_t first = converted.read(out.data(), out.size());
    CHECK(first > 400 && first < 450);
    CHECK(converted.read(out.data() + first, out.size() - first) == 0);
    source.allowance = std::numeric_limits<std::size_t>::max();
    CHECK(converted.read(out.data() + first, out.size() - first) == out.size() - first);
    CHECK(same(out, expected));
}

static void test_no_drift_on_long_runs() {
    const unsigned long long seconds = 60;
    for (const std::uint32_t input : {44100U, 88200U}) {
        for (const std::uint32_t output : {192000U, 128001U}) {
            Sine source(input, 1000.0);
            RateConvertingSource converted(source, output);
            std::vector<StereoFrame> block(4001);
            unsigned long long done = 0;
            const unsigned long long total = seconds * output;
            while (done < total) {
                const std::size_t wanted = total - done < block.size() ? static_cast<std::size_t>(total - done) : block.size();
                CHECK(converted.read(block.data(), wanted) == wanted);
                done += wanted;
            }
            // Exactly one input second for every output second, to the frame.
            CHECK(source.at == (total - 1) * input / output + 1);
            CHECK(source.at == seconds * input);
            const double error = worst_error(converted, 1000.0, total, output / 10);
            std::printf("MEASURED conversion_error_from_%u_after_%llu_s_at_%u = %.1f dB of the tone\n", input, seconds, output,
                        20.0 * std::log10(error / 0.5));
            CHECK(error < 0.5 * 5.0e-5);
        }
    }
}

static void test_faulty_sources() {
    class Broken : public AudioSource {
    public:
        std::uint32_t sample_rate() const override { return 48000; }
        std::size_t read(StereoFrame* frames, std::size_t count) override {
            for (std::size_t i = 0; i < count; ++i) {
                frames[i] = StereoFrame{std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()};
            }
            return count;
        }
    } broken;
    RateConvertingSource converted(broken, 192000);
    for (const StereoFrame& frame : pull(converted, 4000, 100)) {
        CHECK(frame.left == 0.0F && frame.right == 0.0F);
    }
    CHECK(converted.invalid_input() == 2000);

    Sine changing(48000, 1000.0);
    RateConvertingSource follower(changing, 192000);
    StereoFrame frames[16];
    CHECK(follower.read(frames, 16) == 16);
    changing.change_rate(44100);
    CHECK(follower.read(frames, 16) == 0);
}

static void test_equal_rates_pass_through() {
    Sine plain(192000, 1000.0);
    Sine source(192000, 1000.0);
    RateConvertingSource converted(source, 192000);
    CHECK(converted.valid());
    CHECK(converted.delay() == 0.0);
    CHECK(same(pull(converted, 1000, 64), pull(plain, 1000, 64)));
}

static void test_the_generator_takes_a_converted_source() {
    Sine whole_source(44100, 1000.0);
    RateConvertingSource whole(whole_source, 192000);
    MpxGenerator one;
    std::vector<float> expected(30000);
    CHECK(one.render(whole, expected.data(), expected.size()));

    Sine source(44100, 1000.0);
    RateConvertingSource converted(source, 192000);
    MpxGenerator pieces;
    std::vector<float> composite(expected.size());
    std::size_t done = 0;
    for (std::size_t piece = 1; done < composite.size(); piece = piece * 3 % 1999 + 1) {
        const std::size_t wanted = composite.size() - done < piece ? composite.size() - done : piece;
        CHECK(pieces.render(converted, composite.data() + done, wanted));
        done += wanted;
    }
    CHECK(composite == expected);
    CHECK(pieces.counters().underrun == 0);

    source.allowance = 10;
    CHECK(pieces.render(converted, composite.data(), 1000));
    CHECK(pieces.counters().underrun > 900);
}

int main() {
    test_supported_rates();
    test_accuracy_in_the_audio_band();
    test_delay_and_unity_gain();
    test_blocks_do_not_change_the_signal();
    test_an_empty_source_loses_nothing();
    test_no_drift_on_long_runs();
    test_faulty_sources();
    test_equal_rates_pass_through();
    test_the_generator_takes_a_converted_source();
    return check_result();
}
