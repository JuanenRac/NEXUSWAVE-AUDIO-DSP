// NEXUSWAVE-AUDIO-DSP - the RDS of a station on a PC: settings from a file, timetable, "now playing" (TCP and file) and
// UECP, and the groups that would be sent, one line of four hexadecimal blocks each. It does not transmit anything.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
//
// usage: rds_live SETTINGS [--now-playing-file FILE] [--bind ADDRESS] [--rate GROUPS_PER_SECOND] [--groups N]
// The settings file and the "now playing" file are read again when their text changes. The TCP inputs listen on
// 127.0.0.1 unless --bind says otherwise, and only when the settings switch them on.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <mutex>
#include <string>

#include "rds_live.hpp"
#include "rds_sockets.hpp"

using namespace nexuswave::dsp;

namespace {

// The text of a file, or false when it cannot be read.
bool read_file(const std::string& path, std::string& text) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    char data[kRdsMaxFileBytes + 1];
    file.read(data, sizeof data);
    text.assign(data, static_cast<std::size_t>(file.gcount()));
    return true;
}

bool load(RdsLive& live, const std::string& text) {
    const RdsParseResult read = rds_parse(text);
    if (!read.ok) {
        std::fprintf(stderr, "rds_live: the settings cannot be read, line %d\n", read.line);
        return false;
    }
    const std::vector<std::string> errors = live.apply(read.config);
    for (const std::string& error : errors) std::fprintf(stderr, "rds_live: %s\n", error.c_str());
    return errors.empty();
}

}  // namespace

int main(int argc, char** argv) {
    std::string settings_path;
    std::string item_path;
    std::string bind_address = "127.0.0.1";
    double rate = 1187.5 / 104.0;
    long groups = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string name = argv[i];
        if (name.rfind("--", 0) != 0 && settings_path.empty()) {
            settings_path = name;
        } else if (name == "--now-playing-file" && i + 1 < argc) {
            item_path = argv[++i];
        } else if (name == "--bind" && i + 1 < argc) {
            bind_address = argv[++i];
        } else if (name == "--rate" && i + 1 < argc) {
            rate = std::atof(argv[++i]);
        } else if (name == "--groups" && i + 1 < argc) {
            groups = std::atol(argv[++i]);
        } else {
            settings_path.clear();
            break;
        }
    }
    if (settings_path.empty() || rate <= 0.0 || rate > 1000.0) {
        std::fprintf(stderr, "usage: rds_live SETTINGS [--now-playing-file FILE] [--bind ADDRESS] [--rate N] [--groups N]\n");
        return 2;
    }

    RdsScheduler scheduler(RdsProfile::kFull);
    RdsLive live(scheduler);
    std::string settings;
    if (!read_file(settings_path, settings) || !load(live, settings)) return 2;
    std::string item;
    RdsInputServer server(bind_address);
    std::mutex guard;

    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / rate));
    Clock::time_point due = start;
    Clock::time_point files = start;
    while (groups != 0) {
        const Clock::time_point now = Clock::now();
        const std::uint64_t utc = static_cast<std::uint64_t>(std::time(nullptr));
        if (now >= files) {
            files = now + std::chrono::milliseconds(200);
            std::string text;
            if (read_file(settings_path, text) && text != settings) {
                settings = text;
                load(live, settings);  // refused settings leave the ones in use
                item.clear();
            }
            if (!item_path.empty() && read_file(item_path, text) && text != item && live.now_playing(text)) item = text;
        }
        live.tick(utc, static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::seconds>(now - start).count()));
        // Waits in select() until the next group is due, or something arrives, instead of waking every few milliseconds. The
        // files are looked at again every 200 ms, so it never waits longer than that.
        const auto left = std::chrono::ceil<std::chrono::milliseconds>(due - now).count();
        server.poll(live, guard, static_cast<int>(left < 0 ? 0 : left > 200 ? 200 : left));
        const Clock::time_point after = Clock::now();
        if (after < due) continue;
        // A computer that slept or stalled does not send the groups it missed all at once.
        if (after - due > std::chrono::seconds(1)) due = after;
        due += period;
        const std::optional<RdsGroup> group = scheduler.next(utc);
        if (group.has_value()) {
            std::printf("%04X %04X %04X %04X\n", static_cast<unsigned>(group->info[0]), static_cast<unsigned>(group->info[1]),
                        static_cast<unsigned>(group->info[2]), static_cast<unsigned>(group->info[3]));
            std::fflush(stdout);
            if (groups > 0) --groups;
        }
    }
    return 0;
}
