// NEXUSWAVE-AUDIO-DSP - host tests of the programme type name, the country and language codes, the long name, RadioText
// Plus and a sequence of groups of the station.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <map>
#include <string>
#include <vector>

#include "check.hpp"
#include "rds_config.hpp"
#include "rds_scheduler.hpp"

using namespace nexuswave::dsp;

namespace {

RdsConfig station() {
    RdsConfig config;
    config.pi = 0xE2C1;
    config.ps = "NEXUS FM";
    config.radio_text = "Ahora: Volver de Carlos Gardel";
    return config;
}

RdsConfig full_station() {
    RdsConfig config = station();
    config.ptyn = "Tangos";
    config.ecc = 0xE2;
    config.lic = 0x0A;
    config.long_ps = "Radio Yecla";
    config.rtplus_title = "Volver";
    config.rtplus_artist = "Carlos Gardel";
    return config;
}

// Group type and version of the next count groups, as block B says them (2 * type + version).
std::vector<int> kinds(RdsScheduler& engine, int count) {
    std::vector<int> found;
    for (int i = 0; i < count; ++i) {
        found.push_back(engine.next()->info[1] >> 11);
    }
    return found;
}

std::map<int, int> shares(const std::vector<int>& list) {
    std::map<int, int> found;
    for (const int kind : list) ++found[kind / 2];
    return found;
}

void without_the_new_settings_the_rotation_is_the_one_of_before() {
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(station()).empty());
    CHECK((kinds(engine, 8) == std::vector<int>{0, 4, 0, 4, 0, 4, 0, 4}));
}

void the_fourth_slot_takes_each_kind_in_turn_and_half_of_the_groups_stay_0a() {
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(full_station()).empty());
    const std::vector<int> sent = kinds(engine, 800);
    std::map<int, int> found = shares(sent);
    CHECK(found[0] == 400);
    CHECK(found[2] == 240);  // its own slot, and one turn in five of the fourth
    CHECK(found[10] == 40 && found[1] == 40 && found[15] == 40);
    CHECK(found[11] + found[3] == 40);
    CHECK(found[3] == 5);
    for (std::size_t i = 0; i < sent.size(); ++i) {
        if (sent[i] / 2 == 11 || sent[i] / 2 == 3) {
            CHECK(sent[i] / 2 == 3);  // the announcement comes before the first tags
            break;
        }
    }
}

void the_basic_profiles_send_none_of_them() {
    for (const RdsProfile profile : {RdsProfile::kBasic, RdsProfile::kAdvanced}) {
        RdsScheduler engine(profile);
        CHECK(engine.set_config(full_station()).empty());
        for (const auto& [type, count] : shares(kinds(engine, 100))) {
            CHECK(type == 0 || type == 2);
            CHECK(count > 0);
        }
    }
}

void the_fields_of_the_groups() {
    const RdsGroup codes = rds_group_1a(0xE2C1, false, 10, 3, 0x0A);
    CHECK(codes.info[1] == 0x1140 && codes.info[2] == 0x300A && codes.info[3] == 0);
    const RdsGroup name = rds_group_10a(0xE2C1, true, 0, true, "Tangos  ", 1);
    CHECK(name.info[1] == 0xA411);
    CHECK(name.info[2] == (('o' << 8) | 's') && name.info[3] == 0x2020);
    const RdsGroup announce = rds_group_3a_rtplus(0xE2C1, false, 0);
    CHECK(announce.info[1] == 0x3016 && announce.info[2] == 0 && announce.info[3] == 0x4BD7);
    // Title at 7 with 6 characters, artist at 17 with 13; running, toggle 0.
    const auto tags = rds_tags("Ahora: Volver de Carlos Gardel\r", "Volver", "Carlos Gardel");
    CHECK(tags.first.type == 1 && tags.first.start == 7 && tags.first.length == 5);
    CHECK(tags.second.type == 4 && tags.second.start == 17 && tags.second.length == 12);
    const RdsGroup plus = rds_group_11a_rtplus(0xE2C1, false, 0, false, tags.first, tags.second);
    CHECK(plus.info[1] == 0xB008);
    CHECK(plus.info[2] == ((1U << 13) | (7U << 7) | (5U << 1)));
    CHECK(plus.info[3] == ((4U << 11) | (17U << 5) | 12U));
    const auto alone = rds_tags("Carlos Gardel", "", "Carlos Gardel");
    CHECK(alone.first.type == 4 && alone.second.type == 0);
    CHECK(rds_long_ps_data("abc") == "abc\r");
    CHECK(rds_long_ps_data("abcd") == "abcd\r   ");
    CHECK(rds_long_ps_data(std::string(32, 'x')).size() == 32);
    CHECK(rds_long_ps_data("").empty());
    const RdsGroup long_name = rds_group_15a(0xE2C1, false, 0, rds_long_ps_data("abcde"), 1);
    CHECK(long_name.info[1] == 0xF001 && long_name.info[2] == (('e' << 8) | '\r') && long_name.info[3] == 0x2020);
}

void a_new_item_flips_the_toggle_and_a_new_type_name_the_flag() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsConfig config = full_station();
    config.sequence = {0, 0, 11, 10};
    CHECK(engine.set_config(config).empty());
    const auto bit4 = [&engine](int type) {
        for (int i = 0; i < 8; ++i) {
            const RdsGroup group = *engine.next();
            if (group.info[1] >> 12 == type) return (group.info[1] >> 4) & 1;
        }
        return -1;
    };
    CHECK(bit4(11) == 0);
    CHECK(bit4(10) == 0);
    CHECK(engine.set_config(config).empty());  // the same settings again change nothing
    CHECK(bit4(11) == 0);
    config.radio_text = "Ahora: Sur de Anibal Troilo";
    config.rtplus_title = "Sur";
    config.rtplus_artist = "Anibal Troilo";
    config.ptyn = "Milongas";
    CHECK(engine.set_config(config).empty());
    CHECK(bit4(11) == 1);
    CHECK(bit4(10) == 1);
}

void a_sequence_replaces_the_rotation_and_what_is_empty_becomes_0a() {
    RdsScheduler engine(RdsProfile::kFull);
    RdsConfig config = station();
    config.ecc = 0xE2;
    config.sequence = {1, 0, 15, 0, 14};
    CHECK(engine.set_config(config).empty());
    CHECK((kinds(engine, 10) == std::vector<int>{2, 0, 0, 0, 0, 2, 0, 0, 0, 0}));
}

void the_rules_and_the_text_form() {
    const auto errors = [](const RdsConfig& config) { return rds_validate(config); };
    const auto only = [](const char* code) { return std::vector<std::string>{code}; };
    CHECK(errors(full_station()).empty());
    RdsConfig config = full_station();
    config.ptyn = "Nine char";
    CHECK(errors(config) == only("ptyn_invalid"));
    config = full_station();
    config.lic = 128;
    CHECK(errors(config) == only("lic_invalid"));
    config = full_station();
    config.long_ps = std::string(31, 'a') + "\xC3\xB1";  // 33 bytes
    CHECK(errors(config) == only("long_ps_invalid"));
    config.long_ps = "cut \xC3";
    CHECK(errors(config) == only("long_ps_invalid"));
    config.long_ps = "two\rlines";
    CHECK(errors(config) == only("long_ps_invalid"));
    config = full_station();
    config.rtplus_title = "Sur";
    CHECK(errors(config) == only("rtplus_title_invalid"));
    config = full_station();
    config.radio_text = "a title and an artist of more than thirty two characters";
    config.rtplus_title = "a title";
    config.rtplus_artist = "artist of more than thirty two characters";
    config.radio_text = "a title " + config.rtplus_artist;
    CHECK(errors(config) == only("rtplus_artist_invalid"));
    config = full_station();
    config.sequence = {0, 2, 0, 9};
    CHECK(errors(config) == only("sequence_invalid"));
    config.sequence = {0, 2, 2, 11, 10};
    CHECK(errors(config) == only("sequence_needs_0a"));
    config.sequence = std::vector<int>(33, 0);
    CHECK(errors(config) == only("sequence_invalid"));

    const RdsParseResult read = rds_parse(
        "nexuswave-rds=1\npi=E2C1\nptyn=Tangos\necc=E2\nlic=0A\nlong_ps=Radio Yecla\nrtplus_title=A\nrtplus_artist=B\n"
        "sequence=0A,2A,0A,11A\n");
    CHECK(read.ok);
    CHECK(read.config.ptyn == "Tangos" && read.config.ecc == 0xE2 && read.config.lic == 10);
    CHECK(read.config.long_ps == "Radio Yecla" && read.config.rtplus_title == "A" && read.config.rtplus_artist == "B");
    CHECK((read.config.sequence == std::vector<int>{0, 2, 0, 11}));
    const RdsParseResult empty = rds_parse("nexuswave-rds=1\necc=\nlic=\nsequence=\n");
    CHECK(empty.ok && empty.config.ecc == -1 && empty.config.lic == -1 && empty.config.sequence.empty());
    for (const char* line : {"ecc=2", "ecc=e2", "lic=GG", "sequence=0B", "sequence=A", "sequence=0A,", "sequence=16A"}) {
        CHECK(!rds_parse(std::string("nexuswave-rds=1\n") + line + "\n").ok);
    }
}

void a_list_of_names_goes_one_after_the_other() {
    const RdsParseResult read = rds_parse("nexuswave-rds=1\npi=E2C1\nps_mode=frames\nps_frame=2:RADIO\nps_frame=3:A:B\n");
    CHECK(read.ok && read.config.framed && read.config.ps_frames.size() == 2);
    CHECK(read.config.ps_frames[1].repeat == 3 && read.config.ps_frames[1].text == "A:B");
    CHECK(rds_validate(read.config).empty());

    RdsScheduler scheduler(RdsProfile::kBasic);
    CHECK(scheduler.set_config(read.config).empty());
    std::string sent;
    // Group 0A only: segment in the two low bits of block B, two characters in block D.
    for (int group = 0; group < 4 * 7; ++group) {
        const std::optional<RdsGroup> next = scheduler.next();
        CHECK(next.has_value());
        sent += static_cast<char>(next->info[3] >> 8);
        sent += static_cast<char>(next->info[3] & 0xFF);
    }
    const std::string first = "RADIO   ";
    const std::string second = "A:B     ";
    CHECK(sent == first + first + second + second + second + first + first);

    for (const char* line : {"ps_frame=RADIO", "ps_frame=x:RADIO", "ps_frame=1000:A", "ps_mode=frame"}) {
        CHECK(!rds_parse(std::string("nexuswave-rds=1\n") + line + "\n").ok);
    }
    RdsConfig config = read.config;
    config.ps_frames[0].repeat = 1;
    CHECK(rds_validate(config).size() == 1 && rds_validate(config).front() == "ps_frame_invalid");
    config = read.config;
    config.ps_frames[0].text = "nine char";
    CHECK(rds_validate(config).front() == "ps_frame_invalid");
    config = read.config;
    config.ps_frames.clear();
    CHECK(rds_validate(config).front() == "ps_frame_invalid");
    CHECK(rds_parse("nexuswave-rds=1\nrt_ab=keep\n").config.keep_ab);
    CHECK(!rds_parse("nexuswave-rds=1\nrt_ab=yes\n").ok);
}

}  // namespace

int main() {
    a_list_of_names_goes_one_after_the_other();
    without_the_new_settings_the_rotation_is_the_one_of_before();
    the_fourth_slot_takes_each_kind_in_turn_and_half_of_the_groups_stay_0a();
    the_basic_profiles_send_none_of_them();
    the_fields_of_the_groups();
    a_new_item_flips_the_toggle_and_a_new_type_name_the_flag();
    a_sequence_replaces_the_rotation_and_what_is_empty_becomes_0a();
    the_rules_and_the_text_form();
    return check_result();
}
