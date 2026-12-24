// NEXUSWAVE-AUDIO-DSP - writes the composite of synthetic tones to a file of 32-bit floats, for the measurements.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// render_mpx OUTPUT [--rate HZ] [--source-rate HZ] [--converted] [--seconds S] [--left HZ AMPLITUDE] [--right HZ AMPLITUDE] [--add HZ AMPLITUDE] [--pre-emphasis US]
//            [--mono] [--no-rds] [--in-phase] [--pi HEX] [--pty N] [--ps TEXT] [--rt TEXT]
//            [--ps-hex HEX] [--rt-hex HEX] [--af LIST] [--utc SECONDS] [--clock-offset N] [--settings FILE] [--then S FILE] [--pi-at S] [--config FILE] [--limiter on|off] [--limiter-ceiling F]
//            [--limiter-attack MS] [--limiter-release MS] [--set KEY VALUE]
//
// --add puts one more tone on both channels.
// --set gives any key of the configuration file.
// --config reads the settings of the generator from a file (config/mpx.conf is the one of the project); the options after it win.
// --pi-at gives the programme identification of --pi only after S seconds, as a configuration that arrives late would.
//
// --af is a comma separated list in units of 100 kHz (876,995). --utc is the time of the first sample (seconds since 1970) and
// turns the clock time on, with --clock-offset in half hours. --settings reads the settings of the station from a file and
// gives them to the engine as the order rds.apply does; it replaces the options of the programme.
// --then gives a second order after S seconds, as a change made while on air.
// TEXT is UTF-8. --ps-hex and --rt-hex give the bytes of that UTF-8 in hexadecimal, for systems whose command line is not.
// --source-rate runs the tones at 44100, 48000, 88200 or 96000 Hz and converts them; --converted writes the left channel as it leaves the
// converter instead of the composite, to measure the conversion on its own.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "../core/mpx_generator.hpp"
#include "../core/rate_converter.hpp"
#include "../core/rds_order.hpp"

using namespace nexuswave::dsp;

namespace {

class Tones : public AudioSource {
public:
    Tones(std::uint32_t rate, double left_hz, double left, double right_hz, double right)
        : rate_(rate), left_hz_(left_hz), left_(left), right_hz_(right_hz), right_(right) {}

    // A second tone, the same on both channels.
    void add(double hz, double peak) {
        both_hz_ = hz;
        both_ = peak;
    }

    std::uint32_t sample_rate() const override { return rate_; }

    std::size_t read(StereoFrame* frames, std::size_t count) override {
        constexpr double two_pi = 6.283185307179586476925286766559;
        for (std::size_t i = 0; i < count; ++i, ++at_) {
            const double time = static_cast<double>(at_) / rate_;
            frames[i].left = static_cast<float>(left_ * std::sin(two_pi * left_hz_ * time));
            frames[i].right = static_cast<float>(right_ * std::sin(two_pi * right_hz_ * time));
            const float more = static_cast<float>(both_ * std::sin(two_pi * both_hz_ * time));
            frames[i].left += more;
            frames[i].right += more;
        }
        return count;
    }

private:
    std::uint32_t rate_;
    double left_hz_;
    double left_;
    double right_hz_;
    double right_;
    double both_hz_ = 0.0;
    double both_ = 0.0;
    unsigned long long at_ = 0;
};

// One setting of the configuration file or of the command line. Returns false for an unknown key or a value that is not understood.
bool apply_setting(MpxConfig& config, const std::string& key, const std::string& value) {
    if (key == "limiter") {
        if (value != "on" && value != "off") {
            return false;
        }
        config.limiter.enabled = value == "on";
    } else if (key == "limiter_ceiling") {
        config.limiter.ceiling = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "limiter_attack_ms") {
        config.limiter.attack_ms = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "limiter_release_ms") {
        config.limiter.release_ms = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "hf_limiter" || key == "composite_clipper" || key == "power_limit") {
        if (value != "on" && value != "off") {
            return false;
        }
        (key == "hf_limiter" ? config.hf_limiter.enabled : key == "composite_clipper" ? config.clipper.enabled : config.power_limit.enabled) =
            value == "on";
    } else if (key == "hf_limiter_attack_ms") {
        config.hf_limiter.attack_ms = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "hf_limiter_release_ms") {
        config.hf_limiter.release_ms = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "clipper_drive_db") {
        config.clipper.drive_db = static_cast<float>(std::atof(value.c_str()));
    } else if (key == "power_limit_dbr") {
        config.power_limit.limit_dbr = static_cast<float>(std::atof(value.c_str()));
    } else {
        return false;
    }
    return true;
}

std::string trimmed(const std::string& text) {
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

// Lines of the form key = value; # starts a comment.
bool read_config_file(MpxConfig& config, const char* path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "render_mpx: cannot read %s\n", path);
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        line = trimmed(line.substr(0, line.find('#')));
        if (line.empty()) {
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos || !apply_setting(config, trimmed(line.substr(0, equals)), trimmed(line.substr(equals + 1)))) {
            std::fprintf(stderr, "render_mpx: %s: cannot use \"%s\"\n", path, line.c_str());
            return false;
        }
    }
    return true;
}

std::string from_hex(const std::string& hex) {
    std::string bytes;
    for (std::size_t at = 0; at + 1 < hex.size(); at += 2) {
        bytes += static_cast<char>(std::strtoul(hex.substr(at, 2).c_str(), nullptr, 16));
    }
    return bytes;
}

// The store of the simulated node: in memory.
class Kept : public RdsStore {
public:
    bool load(std::string& out) override {
        out = text_;
        return !text_.empty();
    }
    bool save(const std::string& text) override {
        text_ = text;
        return true;
    }

private:
    std::string text_;
};

// Gives the engine the settings of a file as the order rds.apply.
bool send_order(RdsOrders& orders, const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::vector<RdsAnswer> answers = orders.handle({"rds.apply", text, 1});
    if (answers.size() != 2 || answers[1].result != "done") {
        std::fprintf(stderr, "render_mpx: settings refused: %s\n", answers.back().reason.c_str());
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: render_mpx OUTPUT [options]\n");
        return 2;
    }
    MpxConfig config;
    RdsConfig station;
    std::string ps_hex;
    std::string rt_hex;
    std::string settings_path;
    std::string then_path;
    double then_at = 0.0;
    std::optional<std::uint64_t> utc;
    double seconds = 1.0;
    double left_hz = 1000.0;
    double left = 0.0;
    double right_hz = 1000.0;
    double right = 0.0;
    double both_hz = 0.0;
    double both = 0.0;
    std::uint32_t source_rate = 0;
    bool converted_only = false;
    double pi_at = 0.0;
    for (int i = 2; i < argc; ++i) {
        const std::string name = argv[i];
        const int needed = name == "--left" || name == "--right" || name == "--add" || name == "--then" || name == "--set" ? 2 : name == "--mono" || name == "--no-rds" || name == "--in-phase" || name == "--converted" ? 0 : 1;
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
        } else if (name == "--add") {
            both_hz = std::atof(value);
            both = std::atof(argv[i + 2]);
        } else if (name == "--config") {
            if (!read_config_file(config, value)) {
                return 2;
            }
        } else if (name == "--limiter" || name == "--limiter-ceiling" || name == "--limiter-attack" || name == "--limiter-release") {
            const std::string key = name == "--limiter" ? "limiter" : name == "--limiter-ceiling" ? "limiter_ceiling"
                                    : name == "--limiter-attack" ? "limiter_attack_ms" : "limiter_release_ms";
            if (!apply_setting(config, key, value)) {
                std::fprintf(stderr, "render_mpx: %s does not understand %s\n", name.c_str(), value);
                return 2;
            }
        } else if (name == "--set") {
            if (!apply_setting(config, value, argv[i + 2])) {
                std::fprintf(stderr, "render_mpx: --set %s does not understand %s\n", value, argv[i + 2]);
                return 2;
            }
        } else if (name == "--pre-emphasis") {
            config.pre_emphasis_us = std::atof(value);
        } else if (name == "--mono") {
            config.stereo = false;
        } else if (name == "--no-rds") {
            config.rds = false;
        } else if (name == "--in-phase") {
            config.rds_quadrature = false;
        } else if (name == "--pi") {
            station.pi = static_cast<std::uint16_t>(std::strtoul(value, nullptr, 16));
        } else if (name == "--pi-at") {
            pi_at = std::atof(value);
        } else if (name == "--pty") {
            station.pty = static_cast<std::uint8_t>(std::strtoul(value, nullptr, 10));
        } else if (name == "--af") {
            for (const char* at = value; *at != '\0';) {
                char* end = nullptr;
                station.af.push_back(static_cast<int>(std::strtoul(at, &end, 10)));
                if (end == at || (*end != '\0' && *end != ',')) {
                    std::fprintf(stderr, "render_mpx: --af does not understand %s\n", value);
                    return 2;
                }
                at = *end == ',' ? end + 1 : end;
            }
        } else if (name == "--utc") {
            utc = std::strtoull(value, nullptr, 10);
            station.clock = true;
        } else if (name == "--clock-offset") {
            station.clock_offset = std::atoi(value);
        } else if (name == "--settings") {
            settings_path = value;
        } else if (name == "--then") {
            then_at = std::atof(value);
            then_path = argv[i + 2];
        } else if (name == "--ps") {
            station.ps = value;
        } else if (name == "--rt") {
            station.radio_text = value;
        } else if (name == "--ps-hex") {
            station.ps = from_hex(value);
        } else if (name == "--rt-hex") {
            station.radio_text = from_hex(value);
        } else {
            std::fprintf(stderr, "render_mpx: unknown option %s\n", name.c_str());
            return 2;
        }
        i += needed;
    }

    // Said here, with the character that is wrong: the engine only answers with the code of the rule.
    std::string codes;
    for (const RdsTextError& found : {rds_encode_text(station.ps, kRdsPsLength, codes), rds_encode_text(station.radio_text, kRdsTextLength, codes)}) {
        if (!found.ok()) {
            std::fprintf(stderr, "render_mpx: %s\n", rds_text_error_message(found).c_str());
            return 2;
        }
    }
    MpxGenerator generator;
    if (!generator.configure(config) || seconds <= 0.0 || seconds > 60.0) {
        std::fprintf(stderr, "render_mpx: invalid settings\n");
        return 2;
    }
    Kept kept;
    RdsOrders orders(generator.rds(), kept);
    if (!settings_path.empty()) {
        if (!send_order(orders, settings_path)) {
            return 2;
        }
    } else if (station.pi != 0) {
        // Without a programme identification the engine has no settings and no RDS is sent.
        const std::vector<std::string> errors = generator.rds().set_config(station);
        if (!errors.empty()) {
            std::fprintf(stderr, "render_mpx: invalid programme: %s\n", errors.front().c_str());
            return 2;
        }
    }
    if (utc.has_value()) {
        generator.set_utc_time(*utc);
    }
    Tones tones(source_rate != 0 ? source_rate : config.sample_rate, left_hz, left, right_hz, right);
    tones.add(both_hz, both);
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
            const RdsConfig arrives = generator.rds().config();
            generator.rds().clear();
            if (!generator.render(source, composite.data(), late)) {
                return 1;
            }
            if (!generator.rds().set_config(arrives).empty()) {
                return 2;
            }
        }
        std::size_t done = late;
        if (!then_path.empty()) {
            std::size_t change = static_cast<std::size_t>(then_at * config.sample_rate);
            change = change < done ? done : change < composite.size() ? change : composite.size();
            if (!generator.render(source, composite.data() + done, change - done)) {
                return 1;
            }
            if (!send_order(orders, then_path)) {
                return 2;
            }
            done = change;
        }
        if (!generator.render(source, composite.data() + done, composite.size() - done)) {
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
    std::printf("samples=%llu audio_clipped=%llu audio_limited=%llu delay=%zu peak=%.6f limiter_reduced=%llu limiter_clipped=%llu limiter_lowest_gain=%.6f hf_reduced=%llu hf_lowest_share=%.6f clipper_clipped=%llu power_lowest_gain=%.6f power_dbr=%.3f\n",
                static_cast<unsigned long long>(counters.samples), static_cast<unsigned long long>(counters.audio_clipped),
                static_cast<unsigned long long>(counters.audio_limited), generator.audio_delay(), static_cast<double>(counters.peak),
                static_cast<unsigned long long>(counters.limiter_reduced), static_cast<unsigned long long>(counters.limiter_clipped),
                static_cast<double>(counters.limiter_lowest_gain), static_cast<unsigned long long>(counters.hf_reduced),
                static_cast<double>(counters.hf_lowest_share), static_cast<unsigned long long>(counters.clipper_clipped),
                static_cast<double>(counters.power_lowest_gain), generator.power().dbr());
    return written && closed ? 0 : 1;
}
