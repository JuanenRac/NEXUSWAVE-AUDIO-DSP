// NEXUSWAVE-AUDIO-DSP - writes the composite of synthetic tones to a file of 32-bit floats, for the measurements.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// render_mpx OUTPUT [--rate HZ] [--source-rate HZ] [--converted] [--seconds S] [--left HZ AMPLITUDE] [--right HZ AMPLITUDE] [--pre-emphasis US]
//            [--mono] [--no-rds] [--in-phase] [--pi HEX] [--pty N] [--ps TEXT] [--rt TEXT]
//            [--ps-hex HEX] [--rt-hex HEX] [--pi-at S]
//
// --pi-at gives the programme identification of --pi only after S seconds, as a configuration that arrives late would.
//
// TEXT is UTF-8. --ps-hex and --rt-hex give the bytes of that UTF-8 in hexadecimal, for systems whose command line is not.
// --source-rate runs the tones at 44100, 48000, 88200 or 96000 Hz and converts them; --converted writes the left channel as it leaves the
// converter instead of the composite, to measure the conversion on its own.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../core/mpx_generator.hpp"
#include "../core/rate_converter.hpp"

using namespace nexuswave::dsp;

namespace {

class Tones : public AudioSource {
public:
    Tones(std::uint32_t rate, double left_hz, double left, double right_hz, double right)
        : rate_(rate), left_hz_(left_hz), left_(left), right_hz_(right_hz), right_(right) {}

    std::uint32_t sample_rate() const override { return rate_; }

    std::size_t read(StereoFrame* frames, std::size_t count) override {
        constexpr double two_pi = 6.283185307179586476925286766559;
        for (std::size_t i = 0; i < count; ++i, ++at_) {
            const double time = static_cast<double>(at_) / rate_;
            frames[i].left = static_cast<float>(left_ * std::sin(two_pi * left_hz_ * time));
            frames[i].right = static_cast<float>(right_ * std::sin(two_pi * right_hz_ * time));
        }
        return count;
    }

private:
    std::uint32_t rate_;
    double left_hz_;
    double left_;
    double right_hz_;
    double right_;
    unsigned long long at_ = 0;
};

std::string from_hex(const std::string& hex) {
    std::string bytes;
    for (std::size_t at = 0; at + 1 < hex.size(); at += 2) {
        bytes += static_cast<char>(std::strtoul(hex.substr(at, 2).c_str(), nullptr, 16));
    }
    return bytes;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: render_mpx OUTPUT [options]\n");
        return 2;
    }
    MpxConfig config;
    RdsIdentity identity;
    std::string ps;
    std::string text;
    double seconds = 1.0;
    double left_hz = 1000.0;
    double left = 0.0;
    double right_hz = 1000.0;
    double right = 0.0;
    std::uint32_t source_rate = 0;
    bool converted_only = false;
    double pi_at = 0.0;
    for (int i = 2; i < argc; ++i) {
        const std::string name = argv[i];
        const int needed = name == "--left" || name == "--right" ? 2 : name == "--mono" || name == "--no-rds" || name == "--in-phase" || name == "--converted" ? 0 : 1;
        if (i + needed >= argc) {
            std::fprintf(stderr, "render_mpx: %s needs a value\n", name.c_str());
            return 2;
        }
        const char* value = needed > 0 ? argv[i + 1] : "";
        if (name == "--rate") {
            config.sample_rate = static_cast<std::uint32_t>(std::strtoul(value, nullptr, 10));
        } else if (name == "--source-rate") {
            source_rate = static_cast<std::uint32_t>(std::strtoul(value, nullptr, 10));
        } else if (name == "--converted") {
            converted_only = true;
        } else if (name == "--seconds") {
            seconds = std::atof(value);
        } else if (name == "--left") {
            left_hz = std::atof(value);
            left = std::atof(argv[i + 2]);
        } else if (name == "--right") {
            right_hz = std::atof(value);
            right = std::atof(argv[i + 2]);
        } else if (name == "--pre-emphasis") {
            config.pre_emphasis_us = std::atof(value);
        } else if (name == "--mono") {
            config.stereo = false;
        } else if (name == "--no-rds") {
            config.rds = false;
        } else if (name == "--in-phase") {
            config.rds_quadrature = false;
        } else if (name == "--pi") {
            identity.pi = static_cast<std::uint16_t>(std::strtoul(value, nullptr, 16));
        } else if (name == "--pi-at") {
            pi_at = std::atof(value);
        } else if (name == "--pty") {
            identity.pty = static_cast<std::uint8_t>(std::strtoul(value, nullptr, 10));
        } else if (name == "--ps") {
            ps = value;
        } else if (name == "--rt") {
            text = value;
        } else if (name == "--ps-hex") {
            ps = from_hex(value);
        } else if (name == "--rt-hex") {
            text = from_hex(value);
        } else {
            std::fprintf(stderr, "render_mpx: unknown option %s\n", name.c_str());
            return 2;
        }
        i += needed;
    }

    MpxGenerator generator;
    if (!generator.configure(config) || !generator.rds().set_identity(identity) || seconds <= 0.0 || seconds > 60.0) {
        std::fprintf(stderr, "render_mpx: invalid settings\n");
        return 2;
    }
    RdsTextError error;
    if (!generator.rds().set_ps(ps, &error) || !generator.rds().set_radiotext(text, &error)) {
        std::fprintf(stderr, "render_mpx: %s\n", rds_text_error_message(error).c_str());
        return 2;
    }
    Tones tones(source_rate != 0 ? source_rate : config.sample_rate, left_hz, left, right_hz, right);
    RateConvertingSource source(tones, config.sample_rate);
    if (!source.valid()) {
        std::fprintf(stderr, "render_mpx: unsupported source rate\n");
        return 2;
    }
    std::vector<float> composite(static_cast<std::size_t>(seconds * config.sample_rate));
    if (converted_only) {
        std::vector<StereoFrame> frames(composite.size());
        if (source.read(frames.data(), frames.size()) != frames.size()) {
            return 1;
        }
        for (std::size_t i = 0; i < frames.size(); ++i) {
            composite[i] = frames[i].left;
        }
    } else {
        std::size_t late = pi_at > 0.0 ? static_cast<std::size_t>(pi_at * config.sample_rate) : 0;
        late = late < composite.size() ? late : composite.size();
        if (late > 0) {
            const std::uint16_t pi = identity.pi;
            identity.pi = 0;
            generator.rds().set_identity(identity);
            if (!generator.render(source, composite.data(), late)) {
                return 1;
            }
            identity.pi = pi;
            generator.rds().set_identity(identity);
        }
        if (!generator.render(source, composite.data() + late, composite.size() - late)) {
            return 1;
        }
    }
    std::FILE* file = std::fopen(argv[1], "wb");
    if (file == nullptr) {
        std::fprintf(stderr, "render_mpx: cannot write %s\n", argv[1]);
        return 1;
    }
    const bool written = std::fwrite(composite.data(), sizeof(float), composite.size(), file) == composite.size();
    const bool closed = std::fclose(file) == 0;
    const MpxCounters& counters = generator.counters();
    std::printf("samples=%llu audio_clipped=%llu audio_limited=%llu delay=%zu peak=%.6f\n",
                static_cast<unsigned long long>(counters.samples), static_cast<unsigned long long>(counters.audio_clipped),
                static_cast<unsigned long long>(counters.audio_limited), generator.audio_delay(), static_cast<double>(counters.peak));
    return written && closed ? 0 : 1;
}
