// NEXUSWAVE-AUDIO-DSP - host tests of the audio processor and its profiles, with made-up signals.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#include "audio_processor.hpp"
#include "check.hpp"
#include "processor_profile.hpp"
#include "profile_file.hpp"

using namespace nexuswave::dsp;

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr std::uint32_t kRate = 48000;

std::vector<StereoFrame> tone(double hz, double peak, double seconds) {
    std::vector<StereoFrame> frames(static_cast<std::size_t>(seconds * kRate));
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const float value = static_cast<float>(peak * std::sin(2.0 * kPi * hz * static_cast<double>(i) / kRate));
        frames[i] = StereoFrame{value, value};
    }
    return frames;
}

std::vector<StereoFrame> run(AudioProcessor& processor, const std::vector<StereoFrame>& in) {
    std::vector<StereoFrame> out(in.size());
    processor.process(in.data(), out.data(), in.size());
    return out;
}

// Highest and RMS value of the left channel from a given second to the end.
double peak_after(const std::vector<StereoFrame>& frames, double seconds) {
    double peak = 0.0;
    for (std::size_t i = static_cast<std::size_t>(seconds * kRate); i < frames.size(); ++i) {
        peak = std::fmax(peak, std::fabs(frames[i].left));
    }
    return peak;
}

double rms_after(const std::vector<StereoFrame>& frames, double seconds) {
    double sum = 0.0;
    const std::size_t first = static_cast<std::size_t>(seconds * kRate);
    for (std::size_t i = first; i < frames.size(); ++i) {
        sum += static_cast<double>(frames[i].left) * frames[i].left;
    }
    return std::sqrt(sum / static_cast<double>(frames.size() - first));
}

double db(double value) { return 20.0 * std::log10(value); }

// Loud noise with steps and isolated spikes, the same on every run.
std::vector<StereoFrame> harsh(std::size_t count) {
    std::vector<StereoFrame> frames(count);
    std::uint32_t state = 12345;
    const auto next = [&state]() {
        state = state * 1664525U + 1013904223U;
        return static_cast<float>(static_cast<double>(state) / 2147483648.0 - 1.0);
    };
    for (std::size_t i = 0; i < count; ++i) {
        const float level = (i / 3000) % 2 == 0 ? 0.05F : 4.0F;
        frames[i] = StereoFrame{next() * level, next() * level};
        if (i % 7919 == 0) {
            frames[i].right = 7.5F;
        }
    }
    return frames;
}

void test_safe_defaults() {
    const ProcessorSettings safe;
    CHECK(processor_settings_are_valid(safe));
    CHECK(!safe.agc.enabled);
    CHECK(!safe.multiband_enabled);
    CHECK(safe.limiter_enabled);
    CHECK(safe.ceiling_db == -1.0F);
    AudioProcessor processor;
    const auto in = tone(1000.0, 0.5, 0.2);
    const auto out = run(processor, in);
    const std::size_t delay = processor.delay();
    CHECK(delay == 72);  // 1.5 ms at 48 kHz
    bool same = true;
    for (std::size_t i = delay; i < out.size(); ++i) {
        same = same && out[i].left == in[i - delay].left && out[i].right == in[i - delay].right;
    }
    CHECK(same);  // under the ceiling the audio is the same, bit for bit, only later
}

void test_ceiling_is_never_passed() {
    for (const char* name : kBuiltInProfiles) {
        for (const std::uint32_t rate : {32000U, 48000U, 96000U, 192000U}) {
            ProcessorProfile profile;
            CHECK(built_in_profile(name, profile));
            profile.settings.input_gain_db = 12.0F;
            profile.settings.output_gain_db = 12.0F;
            AudioProcessor processor;
            CHECK(processor.configure(profile.settings, rate));
            const float ceiling = static_cast<float>(std::pow(10.0, -1.0 / 20.0));
            bool under = true;
            for (const StereoFrame& frame : harsh(40000)) {
                const StereoFrame out = processor.process(frame);
                under = under && std::fabs(out.left) <= ceiling && std::fabs(out.right) <= ceiling;
            }
            CHECK(under);
            const ProcessorMeters meters = processor.take_meters();
            CHECK(meters.output_clipped == 0);  // the gain did the work, not the clip
            CHECK(meters.limiter_reduction_db > 6.0);
            CHECK(meters.output_peak_dbfs <= -0.999);
        }
    }
}

void test_limiter_off_is_full_scale_clip() {
    ProcessorSettings settings;
    settings.limiter_enabled = false;
    AudioProcessor processor;
    CHECK(processor.configure(settings, kRate));
    CHECK(processor.delay() == 0);
    const StereoFrame out = processor.process(StereoFrame{3.0F, -3.0F});
    CHECK(out.left == 1.0F && out.right == -1.0F);
    CHECK(processor.take_meters().output_clipped == 2);
}

void test_agc() {
    ProcessorSettings settings;
    settings.agc.enabled = true;
    AudioProcessor processor;
    // A quiet tone (-30 dB RMS) is raised by no more than the most allowed; a loud one is brought down to the target.
    CHECK(processor.configure(settings, kRate));
    const auto quiet = run(processor, tone(1000.0, 0.0447, 20.0));
    CHECK(std::fabs(db(rms_after(quiet, 19.0)) - (-21.0)) < 0.5);
    CHECK(std::fabs(processor.take_meters().agc_gain_db - 9.0) < 0.2);
    CHECK(processor.configure(settings, kRate));
    const auto loud = run(processor, tone(1000.0, 0.5, 8.0));
    CHECK(std::fabs(db(rms_after(loud, 7.0)) - (-18.0)) < 0.5);
    // A pause holds the gain: nothing under the gate is raised.
    const double held = processor.take_meters().agc_gain_db;
    run(processor, tone(1000.0, 0.001, 10.0));
    CHECK(std::fabs(processor.take_meters().agc_gain_db - held) < 0.3);
}

void test_crossover_is_flat() {
    ProcessorSettings settings;
    settings.multiband_enabled = true;
    settings.limiter_enabled = false;
    for (BandSettings& band : settings.bands) {
        band.ratio = 1.0F;
    }
    AudioProcessor processor;
    for (const double hz : {30.0, 100.0, 150.0, 400.0, 1000.0, 4000.0, 7000.0, 15000.0}) {
        CHECK(processor.configure(settings, kRate));
        const auto out = run(processor, tone(hz, 0.25, 1.0));
        CHECK(std::fabs(db(rms_after(out, 0.5) / (0.25 / std::sqrt(2.0)))) < 0.05);
    }
}

void test_band_compression() {
    ProcessorSettings settings;
    settings.multiband_enabled = true;
    settings.limiter_enabled = false;
    for (BandSettings& band : settings.bands) {
        band = BandSettings{-24.0F, 4.0F, 1.0F, 500.0F, 0.0F};
    }
    AudioProcessor processor;
    CHECK(processor.configure(settings, kRate));
    const auto out = run(processor, tone(1000.0, 0.5, 1.0));  // -6 dB peak, 18 dB over the threshold
    const ProcessorMeters meters = processor.take_meters();
    CHECK(meters.band_reduction_db[1] > 12.0 && meters.band_reduction_db[1] < 14.0);
    CHECK(meters.band_reduction_db[0] < 0.1 && meters.band_reduction_db[2] < 0.1);
    CHECK(std::fabs(db(peak_after(out, 0.5)) - (-19.5)) < 1.0);
    // The same gain on both channels: the image does not move.
    CHECK(processor.configure(settings, kRate));
    bool linked = true;
    for (const StereoFrame& frame : tone(1000.0, 0.5, 0.2)) {
        const StereoFrame result = processor.process(StereoFrame{frame.left, frame.left * 0.25F});
        linked = linked && std::fabs(result.right - result.left * 0.25F) < 1.0e-6F;
    }
    CHECK(linked);
}

void test_bad_input() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    ProcessorProfile profile;
    CHECK(built_in_profile("speech", profile));
    AudioProcessor processor;
    CHECK(processor.configure(profile.settings, kRate));
    processor.process(StereoFrame{nan, inf});
    processor.process(StereoFrame{-inf, 1.0e30F});
    processor.process(StereoFrame{-1.0e30F, nan});
    bool finite = true;
    for (const StereoFrame& frame : tone(440.0, 0.3, 1.0)) {
        const StereoFrame out = processor.process(frame);
        finite = finite && std::isfinite(out.left) && std::isfinite(out.right) && std::fabs(out.left) <= 1.0F;
    }
    CHECK(finite);
    const ProcessorMeters meters = processor.take_meters();
    CHECK(meters.invalid_input == 4);
    CHECK(meters.input_held == 2);
    const std::string json = processor_meters_to_json(meters);
    CHECK(json.find("nan") == std::string::npos && json.find("inf") == std::string::npos);
    CHECK(json.find("\"invalid_input\":4,") != std::string::npos);
    CHECK(processor.take_meters().frames == 0);
}

void test_refused_settings_change_nothing() {
    AudioProcessor processor;
    ProcessorSettings bad;
    bad.ceiling_db = 0.5F;
    CHECK(!processor.configure(bad, kRate));
    bad = ProcessorSettings{};
    bad.input_gain_db = std::numeric_limits<float>::quiet_NaN();
    CHECK(!processor.configure(bad, kRate));
    bad = ProcessorSettings{};
    bad.bands[2].ratio = 0.5F;
    CHECK(!processor.configure(bad, kRate));
    CHECK(!processor.configure(ProcessorSettings{}, 8000));
    CHECK(processor.sample_rate() == kRate);
    CHECK(processor.settings().ceiling_db == -1.0F);
}

void test_profile_text() {
    for (const char* name : kBuiltInProfiles) {
        ProcessorProfile profile;
        CHECK(built_in_profile(name, profile));
        CHECK(processor_settings_are_valid(profile.settings));
        std::string text;
        CHECK(profile_to_text(profile, text));
        ProcessorProfile read;
        CHECK(profile_from_text(text, read));
        std::string again;
        CHECK(profile_to_text(read, again));
        CHECK(again == text);
    }
    ProcessorProfile out;
    out.name = "untouched";
    CHECK(!built_in_profile("none", out));
    CHECK(profile_from_text("NXPROC 1\r\n# a comment\r\nname = mine\r\nceiling_db=-3\r\nend\r\n", out));
    CHECK(out.name == "mine" && out.settings.ceiling_db == -3.0F && out.settings.limiter_enabled);
    out.name = "untouched";
    const char* refused[] = {
        "",
        "name = a\nend\n",
        "NXPROC 1\nname = a\n",                              // cut before the end
        "NXPROC 1\nend\n",                                   // no name
        "NXPROC 1\nname = ../a\nend\n",
        "NXPROC 1\nname = a\nceiling_db = 3\nend\n",
        "NXPROC 1\nname = a\nceiling_db = nan\nend\n",
        "NXPROC 1\nname = a\nceiling_db = -1e3\nend\n",
        "NXPROC 1\nname = a\nceiling_db = -3,5\nend\n",
        "NXPROC 1\nname = a\nceiling_db = \nend\n",
        "NXPROC 1\nname = a\nlimiter = maybe\nend\n",
        "NXPROC 1\nname = a\nloudness = 3\nend\n",
        "NXPROC 1\nname = a\nagc = on\nagc = off\nend\n",
        "NXPROC 1\nname = a\nend\nagc = on\n",
    };
    for (const char* text : refused) {
        std::string error;
        CHECK(!profile_from_text(text, out, &error));
        CHECK(!error.empty());
        CHECK(out.name == "untouched");
    }
    CHECK(!profile_from_text(std::string(kMaxProfileBytes + 1, '#'), out));
    ProcessorProfile invalid;
    invalid.name = "Bad Name";
    std::string text = "kept";
    CHECK(!profile_to_text(invalid, text) && text == "kept");
}

void test_profile_files() {
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / "nexuswave-profile-test";
    std::filesystem::create_directories(folder);
    ProcessorProfile profile;
    CHECK(built_in_profile("music", profile));
    profile.name = "evening";
    CHECK(save_profile_file(folder, profile));
    profile.settings.ceiling_db = -2.0F;
    CHECK(save_profile_file(folder, profile));  // over the previous one
    ProcessorProfile read;
    CHECK(load_profile_file(folder, "evening", read));
    CHECK(read.settings.ceiling_db == -2.0F && read.settings.multiband_enabled);
    CHECK(!load_profile_file(folder, "missing", read));
    CHECK(!load_profile_file(folder, "../evening", read));
    std::filesystem::copy_file(folder / "evening.profile", folder / "other.profile",
                               std::filesystem::copy_options::overwrite_existing);
    CHECK(!load_profile_file(folder, "other", read));
    std::filesystem::remove_all(folder);
}

}  // namespace

int main() {
    test_safe_defaults();
    test_ceiling_is_never_passed();
    test_limiter_off_is_full_scale_clip();
    test_agc();
    test_crossover_is_flat();
    test_band_compression();
    test_bad_input();
    test_refused_settings_change_nothing();
    test_profile_text();
    test_profile_files();
    return check_result();
}
