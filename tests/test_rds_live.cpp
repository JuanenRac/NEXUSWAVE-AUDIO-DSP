// NEXUSWAVE-AUDIO-DSP - host tests of UECP, "now playing", the timetable, free groups and open data announcements.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <string>
#include <vector>

#include "check.hpp"
#include "rds_live.hpp"

using namespace nexuswave::dsp;

namespace {

using Bytes = std::vector<std::uint8_t>;

const std::string kStation = "nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\nradiotext=Radio de Yecla\npty=10\n";
constexpr std::uint64_t kThursdayNoonUtc = 1798113600;  // 2026-12-24 12:00 UTC

RdsConfig config_of(const std::string& extra) {
    const RdsParseResult read = rds_parse(kStation + extra);
    CHECK(read.ok);
    return read.config;
}

std::vector<RdsGroup> send(RdsScheduler& engine, int count) {
    std::vector<RdsGroup> groups;
    for (int i = 0; i < count; ++i) {
        const auto group = engine.next();
        if (group.has_value()) groups.push_back(*group);
    }
    return groups;
}

// What a receiver would show: the name from 0A and the RadioText from 2A, after enough groups.
std::string name_on_air(RdsScheduler& engine) {
    std::string name(8, '?');
    for (const RdsGroup& group : send(engine, 80)) {
        if (group.info[1] >> 11 != 0) continue;
        const int segment = group.info[1] & 3;
        name[static_cast<std::size_t>(2 * segment)] = static_cast<char>(group.info[3] >> 8);
        name[static_cast<std::size_t>(2 * segment + 1)] = static_cast<char>(group.info[3] & 0xFF);
    }
    return rds_decode_text(name);
}

std::string text_on_air(RdsScheduler& engine) {
    std::string text(64, '\r');
    for (const RdsGroup& group : send(engine, 160)) {
        if (group.info[1] >> 11 != 4) continue;
        const std::size_t at = static_cast<std::size_t>(group.info[1] & 15) * 4;
        text[at] = static_cast<char>(group.info[2] >> 8);
        text[at + 1] = static_cast<char>(group.info[2] & 0xFF);
        text[at + 2] = static_cast<char>(group.info[3] >> 8);
        text[at + 3] = static_cast<char>(group.info[3] & 0xFF);
    }
    return rds_decode_text(text.substr(0, text.find('\r')));
}

RdsUecpResult feed(RdsLive& live, UecpReader& reader, const Bytes& message) {
    const Bytes frame = uecp_frame(message);
    return live.uecp(reader, frame.data(), frame.size());
}

Bytes join(Bytes head, const std::string& tail) {
    head.insert(head.end(), tail.begin(), tail.end());
    return head;
}

void the_frames_of_uecp() {
    // CRC-16 CCITT from FFFF and inverted: the published check value of "123456789".
    const std::string check = "123456789";
    CHECK(uecp_crc(reinterpret_cast<const std::uint8_t*>(check.data()), check.size()) == 0xD64E);
    // FD, FE and FF never travel between the delimiters.
    const Bytes frame = uecp_frame({kUecpPi, 0, 0, 0xFE, 0xFD}, 1023, 63, 0xFF);
    CHECK(frame.front() == kUecpStart && frame.back() == kUecpStop);
    for (std::size_t i = 1; i + 1 < frame.size(); ++i) CHECK(frame[i] != 0xFE && frame[i] != 0xFF);
    UecpReader reader;
    UecpFrame read;
    int found = 0;
    for (const std::uint8_t byte : frame) found += reader.push(byte, read) ? 1 : 0;
    CHECK(found == 1 && read.site == 1023 && read.encoder == 63);
    CHECK((read.message == Bytes{kUecpPi, 0, 0, 0xFE, 0xFD}));
    // A changed byte, a cut frame and noise are counted and give nothing.
    Bytes bad = uecp_frame({kUecpPty, 0, 0, 5});
    bad[5] ^= 1;
    for (const std::uint8_t byte : bad) CHECK(!reader.push(byte, read));
    for (const std::uint8_t byte : Bytes{kUecpStart, 0, 0, 1, kUecpStop, 7, 8, kUecpStart, kUecpEscape, 9, kUecpStop}) {
        CHECK(!reader.push(byte, read));
    }
    CHECK(reader.counters().frames == 1 && reader.counters().bad_crc == 1 && reader.counters().bad_frame == 2);
    // An element with an unknown code ends the reading of the message.
    const UecpElements elements = uecp_elements({kUecpPty, 0, 0, 5, 0x99, 1, 2});
    CHECK(elements.list.size() == 1 && !elements.complete);
    CHECK(!uecp_elements({kUecpPs, 0, 0, 'A'}).complete);
}

void uecp_is_off_until_the_station_switches_it_on() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of("")).empty());
    UecpReader reader;
    CHECK(feed(live, reader, join({kUecpPs, 0, 0}, "UECP ON ")).accepted == 0);
    CHECK(name_on_air(engine) == "NEXUS FM");
}

void uecp_changes_what_is_on_air() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of("uecp=1\n")).empty());
    UecpReader reader;
    Bytes message = join({kUecpPs, 0, 0}, "DIRECTO ");
    const std::string text = "Canci\x82n";  // 0x82 is e with acute in the RDS table
    message = join(message, "");
    message.insert(message.end(), {kUecpRadioText, 0, 0, static_cast<std::uint8_t>(text.size() + 1), 0});
    message = join(message, text);
    message.insert(message.end(), {kUecpPty, 0, 0, 3, kUecpTaTp, 0, 0, 3, kUecpMs, 0, 0, 0});
    CHECK(feed(live, reader, message).accepted == 1);
    CHECK(name_on_air(engine) == "DIRECTO ");
    CHECK(text_on_air(engine) == "Canci\xC3\xA9n");
    CHECK(engine.config().pty == 3 && engine.config().tp && engine.config().ta && !engine.config().music);

    // The identification only when the station allows it; another programme service is not ours.
    CHECK(feed(live, reader, {kUecpPi, 0, 0, 0x12, 0x34}).ignored == 1);
    CHECK(engine.config().pi == 0xE2C1);
    CHECK(feed(live, reader, {kUecpPty, 0, 7, 4}).ignored == 1);
    CHECK(engine.config().pty == 3);
    // A frame that breaks a rule is not used at all.
    Bytes wrong = {kUecpPty, 0, 0, 4, kUecpTaTp, 0, 0, 1};  // TA without TP
    CHECK(feed(live, reader, wrong).refused == 1);
    CHECK(engine.config().pty == 3);
    // Switched off and on again by the source.
    CHECK(feed(live, reader, {kUecpRdsOn, 0}).accepted == 1);
    CHECK(!engine.next().has_value());
    CHECK(feed(live, reader, {kUecpRdsOn, 1}).accepted == 1);
    CHECK(engine.next().has_value());
    // New settings of the station drop what UECP had given.
    CHECK(live.apply(config_of("uecp=1\nuecp_pi=1\nuecp_site=5\n")).empty());
    CHECK(name_on_air(engine) == "NEXUS FM");
    CHECK(feed(live, reader, {kUecpPi, 0, 0, 0x12, 0x34}).accepted == 1);
    CHECK(engine.config().pi == 0x1234);
    const Bytes other_site = uecp_frame({kUecpPty, 0, 0, 9}, 6, 0);
    CHECK(live.uecp(reader, other_site.data(), other_site.size()).accepted == 0);
}

void uecp_free_groups_af_codes_and_sequence() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of("uecp=1\n")).empty());
    UecpReader reader;
    CHECK(feed(live, reader, {kUecpFreeGroup, 8 << 1, 0, 0x15, 0x12, 0x34, 0xAB, 0xCD}).accepted == 1);
    int seen = 0;
    for (const RdsGroup& group : send(engine, 40)) {
        if (group.info[1] >> 11 != 16) continue;
        ++seen;
        CHECK((group.info[1] & 31) == 0x15 && group.info[2] == 0x1234 && group.info[3] == 0xABCD);
    }
    CHECK(seen == 1);
    // A group the engine builds itself is refused.
    CHECK(feed(live, reader, {kUecpFreeGroup, 0, 0, 0, 0, 0, 0, 0}).ignored == 1);
    CHECK(feed(live, reader, {kUecpAf, 0, 0, 6, 0, 0, 226, 1, 112, 0}).accepted == 1);
    CHECK((engine.config().af == std::vector<int>{876, 987}));
    CHECK(feed(live, reader, {kUecpSequence, 0, 3, 0, 4, 0}).accepted == 1);
    CHECK((engine.config().sequence == std::vector<int>{0, 2, 0}));
    CHECK(feed(live, reader, {kUecpSlowLabelling, 0, 0x00, 0xE2, kUecpSlowLabelling, 0, 0x30, 0x0A}).accepted == 1);
    CHECK(engine.config().ecc == 0xE2 && engine.config().lic == 0x0A);
    CHECK(feed(live, reader, join({kUecpPtyn, 0, 0}, "Tangos  ")).accepted == 1);
    CHECK(engine.config().ptyn == "Tangos");
}

void free_groups_and_open_data_of_the_settings() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of("oda=12A:CD46:0102\nfree_group=12A:05:1111:2222\nfree_group=9B:00:3333\n")).empty());
    int announced = 0;
    int data_a = 0;
    int data_b = 0;
    const std::vector<RdsGroup> sent = send(engine, 400);
    for (const RdsGroup& group : sent) {
        const int kind = group.info[1] >> 11;
        if (kind == 6) {
            ++announced;
            CHECK((group.info[1] & 31) == (12 << 1) && group.info[2] == 0x0102 && group.info[3] == 0xCD46);
        } else if (kind == 24) {
            ++data_a;
            CHECK((group.info[1] & 31) == 5 && group.info[2] == 0x1111 && group.info[3] == 0x2222);
        } else if (kind == 19) {
            ++data_b;
            CHECK(group.info[2] == 0xE2C1 && group.info[3] == 0x3333);  // version B: block C is the PI
        }
    }
    CHECK(announced > 0 && data_a > 0 && data_b > 0);
    std::size_t names = 0;
    for (const RdsGroup& group : sent) names += group.info[1] >> 11 == 0 ? 1U : 0U;
    CHECK(names * 2 >= sent.size());
    // The other profiles send none of them.
    RdsScheduler basic(RdsProfile::kAdvanced);
    CHECK(basic.set_config(config_of("oda=12A:CD46:0102\nfree_group=12A:05:1111:2222\n")).empty());
    for (const RdsGroup& group : send(basic, 100)) CHECK(group.info[1] >> 12 == 0 || group.info[1] >> 12 == 2);
    // A sequence of the station can name them.
    CHECK(live.apply(config_of("free_group=8A:01:0001:0002\nsequence=0A,8A\n")).empty());
    const std::vector<RdsGroup> ordered = send(engine, 10);
    int eights = 0;
    for (const RdsGroup& group : ordered) eights += group.info[1] >> 12 == 8 ? 1 : 0;
    CHECK(eights == 5);
}

void the_rules_of_the_new_keys() {
    const auto first_error = [](const std::string& extra) {
        const RdsParseResult read = rds_parse(kStation + extra);
        if (!read.ok) return std::string("unreadable");
        const std::vector<std::string> errors = rds_validate(read.config);
        return errors.empty() ? std::string() : errors.front();
    };
    CHECK(first_error("free_group=0A:00:0000:0000\n") == "free_group_invalid");
    CHECK(first_error("free_group=11A:00:0000:0000\nrtplus_title=Radio\n") == "free_group_invalid");
    CHECK(first_error("free_group=8A:00:0000\n") == "unreadable");
    CHECK(first_error("free_group=8A:20:0000:0000\n") == "unreadable");
    CHECK(first_error("oda=2A:CD46:0000\n") == "oda_invalid");
    CHECK(first_error("slot.days=8\n") == "slot_invalid");
    CHECK(first_error("slot.days=1\nslot.from=24:00\n") == "unreadable");
    CHECK(first_error("slot.from=10:00\n") == "unreadable");
    CHECK(first_error("uecp_port=0\n") == "input_port_invalid");
    CHECK(first_error("uecp_allow=192.168.0.300\n") == "input_allow_invalid");
    CHECK(first_error("uecp_encoder=64\n") == "uecp_address_invalid");
    CHECK(first_error("now_playing_hold=-1\n") == "now_playing_invalid");
    CHECK(first_error("uecp=1\nuecp_port=4001\nnow_playing=1\nschedule=1\n").empty());
    // From the factory every input and the timetable are off.
    const RdsConfig plain = config_of("");
    CHECK(!plain.inputs.uecp && !plain.inputs.now_playing && !plain.schedule && !plain.inputs.uecp_pi &&
          !plain.inputs.now_playing_rtplus);
}

void now_playing_makes_the_radiotext() {
    CHECK(rds_now_playing_line("Carlos Gardel - Volver\r\n").artist == "Carlos Gardel");
    CHECK(rds_now_playing_line("A - B\tC").artist == "A - B");
    CHECK(rds_now_playing_line("Solo un titulo").title == "Solo un titulo");
    // Not trusted: control characters dropped, unknown ones replaced, cut at 64.
    CHECK(rds_clean_text("  a\x01\x62 \xE2\x98\x83 ", 64) == "ab ?");
    CHECK(rds_clean_text(std::string(100, 'x'), 64).size() == 64);
    CHECK(rds_clean_text("\xFF\xFE", 64) == "??");

    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of("")).empty());
    CHECK(!live.now_playing("A - B"));
    CHECK(text_on_air(engine) == "Radio de Yecla");
    CHECK(live.apply(config_of("now_playing=1\nnow_playing_format=Ahora: {title} de {artist}\nnow_playing_rtplus=1\n"
                               "now_playing_hold=60\n"))
              .empty());
    live.tick(std::nullopt, 1000);
    CHECK(live.now_playing("Carlos Gardel - Volver"));
    CHECK(text_on_air(engine) == "Ahora: Volver de Carlos Gardel");
    CHECK(engine.config().rtplus_title == "Volver" && engine.config().rtplus_artist == "Carlos Gardel");
    live.tick(std::nullopt, 1059);
    CHECK(live.item_on_air());
    live.tick(std::nullopt, 1060);  // the item is old: back to the text of the station
    CHECK(!live.item_on_air() && text_on_air(engine) == "Radio de Yecla");
    CHECK(live.now_playing("Volver"));
    CHECK(text_on_air(engine) == "Volver");
    CHECK(live.now_playing(""));
    CHECK(text_on_air(engine) == "Radio de Yecla");
    CHECK(!live.now_playing(std::string(513, 'x')));
}

void the_timetable() {
    const std::string slots =
        "schedule=1\nclock_offset=2\n"
        "slot.days=4\nslot.from=13:00\nslot.to=14:00\nslot.ps=MEDIODIA\nslot.radiotext=Noticias\nslot.pty=1\nslot.ta=1\nslot.tp=1\n"
        "slot.days=4\nslot.from=23:00\nslot.to=01:00\nslot.ps=NOCHE\n"
        "slot.days=1234567\nslot.on=0\nslot.ps=APAGADO\n";
    RdsScheduler engine(RdsProfile::kFull);
    RdsLive live(engine);
    CHECK(live.apply(config_of(slots)).empty());
    CHECK(name_on_air(engine) == "NEXUS FM");  // without the time no entry holds
    live.tick(kThursdayNoonUtc, 0);            // 13:00 local, a Thursday
    CHECK(name_on_air(engine) == "MEDIODIA");
    CHECK(text_on_air(engine) == "Noticias");
    CHECK(engine.config().pty == 1 && engine.config().ta);
    live.tick(kThursdayNoonUtc + 3600, 1);  // 14:00: over
    CHECK(name_on_air(engine) == "NEXUS FM" && engine.config().pty == 10);
    live.tick(kThursdayNoonUtc + 12 * 3600, 2);  // Friday 01:00 local: the night of Thursday is over
    CHECK(name_on_air(engine) == "NEXUS FM");
    live.tick(kThursdayNoonUtc + 11 * 3600 + 1800, 3);  // Friday 00:30: still the night of Thursday
    CHECK(name_on_air(engine) == "NOCHE   ");
    // The switch of the timetable.
    std::string off = slots;
    off.replace(off.find("schedule=1"), 10, "schedule=0");
    CHECK(live.apply(config_of(off)).empty());
    CHECK(name_on_air(engine) == "NEXUS FM");
}

}  // namespace

void only_local_addresses_connect() {
    const auto at = [](std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) {
        return rds_local_address((a << 24) | (b << 16) | (c << 8) | d);
    };
    CHECK(at(127, 0, 0, 1) && at(10, 1, 2, 3) && at(192, 168, 0, 180) && at(169, 254, 9, 9));
    CHECK(at(172, 16, 0, 1) && at(172, 31, 255, 254));
    CHECK(!at(172, 15, 0, 1) && !at(172, 32, 0, 1) && !at(192, 169, 0, 1) && !at(169, 253, 0, 1));
    CHECK(!at(8, 8, 8, 8) && !at(100, 64, 0, 1) && !at(11, 0, 0, 1) && !at(0, 0, 0, 0));
}

int main() {
    only_local_addresses_connect();
    the_frames_of_uecp();
    uecp_is_off_until_the_station_switches_it_on();
    uecp_changes_what_is_on_air();
    uecp_free_groups_af_codes_and_sequence();
    free_groups_and_open_data_of_the_settings();
    the_rules_of_the_new_keys();
    now_playing_makes_the_radiotext();
    the_timetable();
    return check_result();
}
