// NEXUSWAVE-AUDIO-DSP - host tests of the traffic message channel (ALERT-C, ISO 14819-1) and the emergency warnings (IEC
// 62106). The expected words are written bit by bit from the field layout of the standards, not with the encoder.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <string>
#include <vector>

#include "check.hpp"
#include "rds_config.hpp"
#include "rds_live.hpp"
#include "rds_order.hpp"
#include "rds_scheduler.hpp"

using namespace nexuswave::dsp;

namespace {

const char* const kStation = "nexuswave-rds=1\npi=E2C1\nps=NEXUS FM\n";

RdsConfig read(const std::string& more) {
    const RdsParseResult result = rds_parse(kStation + more);
    CHECK(result.ok);
    return result.config;
}

bool refused(const std::string& more, const std::string& code) {
    const RdsParseResult result = rds_parse(kStation + more);
    if (!result.ok) return false;
    for (const std::string& error : rds_validate(result.config)) {
        if (error == code) return true;
    }
    return false;
}

std::vector<RdsGroup> take(RdsScheduler& engine, int count) {
    std::vector<RdsGroup> groups;
    for (int i = 0; i < count; ++i) groups.push_back(*engine.next());
    return groups;
}

unsigned type_of(const RdsGroup& group) { return group.info[1] >> 12; }
unsigned low_of(const RdsGroup& group) { return group.info[1] & 0x1FU; }
unsigned pty_of(const RdsGroup& group) { return (group.info[1] >> 5) & 0x1FU; }

void the_features_are_off_from_the_factory() {
    const RdsConfig config = read("");
    CHECK(!config.tmc.on && !config.ews.on && config.ews.alarm == RdsAlarm::kOff);
    CHECK(rds_validate(config).empty());
    // Messages written down but switched off send nothing.
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(read("tmc_message=100:101:+1:0:0\news_id=123\news_message=01:2222:3333\news_alarm=alarm\n")).empty());
    for (const RdsGroup& group : take(engine, 200)) CHECK(type_of(group) == 0 && pty_of(group) == 0);
}

void a_single_group_message() {
    const RdsTmcMessage message = read("tmc_message=12345:101:-3:5:1\n").tmc.messages.at(0);
    const std::vector<RdsTmcWords> words = rds_tmc_words(message, 1);
    CHECK(words.size() == 1);
    CHECK(words[0].low == 0x0D);  // T=0, F=1, duration 101
    CHECK(words[0].c == ((1U << 15) | (1U << 14) | (3U << 11) | 101U));  // diversion, negative, extent, event
    CHECK(words[0].d == 12345);
}

void a_message_of_several_groups() {
    // Fields: speed limit (label 3, 5 bits) and destination (label 11, 16 bits): 9 + 20 = 29 bits, two more groups.
    const RdsTmcMessage message = read("tmc_message=500:201:+2:0:0:3=17:11=43981\n").tmc.messages.at(0);
    const std::vector<RdsTmcWords> words = rds_tmc_words(message, 4);
    CHECK(words.size() == 3);
    CHECK(words[0].low == 4 && words[1].low == 4 && words[2].low == 4);  // T=0, F=0, continuity index
    CHECK(words[0].c == ((1U << 15) | (2U << 11) | 201U) && words[0].d == 500);
    // 0011 10001 1011 1010101111001101 and zeros, 28 bits in each group.
    const std::uint32_t first = 0x3U << 24 | 17U << 19 | 0xBU << 15 | (43981U >> 1);
    CHECK(words[1].c == ((1U << 14) | (1U << 12) | (first >> 16)));  // second group, one follows
    CHECK(words[1].d == (first & 0xFFFFU));
    CHECK(words[2].c == (43981U & 1U) << 11);  // not the second, none follows
    CHECK(words[2].d == 0);
    // The duration and the diversion of such a message travel as fields 0 and 1.
    const RdsTmcMessage both = read("tmc_message=500:201:+2:6:1:4=9\n").tmc.messages.at(0);
    const std::vector<RdsTmcField> sent = rds_tmc_sent_fields(both);
    CHECK(sent.size() == 3 && sent[0].label == 0 && sent[0].value == 6 && sent[1].label == 1 && sent[1].value == 5);
    CHECK((rds_tmc_words(both, 1)[0].c & 0x4000U) == 0);
}

void the_announcement_and_the_provider() {
    RdsTmc tmc = read("tmc=1\ntmc_ltn=1\ntmc_sid=33\ntmc_scope=NR\ntmc_gap=8\ntmc_afi=1\ntmc_provider=NexusTMC\n").tmc;
    CHECK(rds_tmc_announcement(tmc, 0) == ((1 << 6) | (1 << 5) | (1 << 2) | (1 << 1)));
    CHECK(rds_tmc_announcement(tmc, 1) == ((1 << 14) | (2 << 12) | (33 << 6)));
    const std::vector<RdsTmcWords> name = rds_tmc_provider_words(tmc);
    CHECK(name.size() == 2 && name[0].low == 0x14 && name[1].low == 0x15);
    CHECK(name[0].c == 0x4E65 && name[0].d == 0x7875 && name[1].c == 0x7354 && name[1].d == 0x4D43);
}

void the_engine_announces_and_repeats_the_messages() {
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(read("tmc=1\ntmc_ltn=7\ntmc_provider=ROADS\ntmc_message=1:101:+0:0:0\n"
                                 "tmc_message=2:102:+0:0:0:5=200\n")).empty());
    std::vector<RdsGroup> tmc;
    int others = 0;
    for (const RdsGroup& group : take(engine, 600)) {
        if (type_of(group) == 8 || type_of(group) == 3) {
            CHECK(others >= 5);
            others = 0;
            tmc.push_back(group);
        } else {
            CHECK(type_of(group) == 0);
            ++others;
        }
    }
    CHECK(tmc.size() == 100);
    CHECK(tmc[0].info[1] >> 11 == 6 && low_of(tmc[0]) == 16 && tmc[0].info[3] == 0xCD46 && tmc[0].info[2] == (7 << 6 | 1 << 2));
    // Message 1 twice in a row, then the two groups of message 2 twice.
    CHECK(tmc[1].info[3] == 1 && tmc[2].info[3] == 1 && tmc[1].info == tmc[2].info);
    CHECK(tmc[3].info[3] == 2 && (tmc[3].info[2] & 0x8000U) != 0 && (tmc[4].info[2] & 0x8000U) == 0);
    CHECK(tmc[3].info == tmc[5].info && tmc[4].info == tmc[6].info);
    int variants[2] = {0, 0};
    int names = 0;
    for (const RdsGroup& group : tmc) {
        if (type_of(group) == 3) ++variants[group.info[2] >> 14];
        if (type_of(group) == 8 && low_of(group) >= 0x14) ++names;
    }
    CHECK(variants[0] >= 3 && variants[1] >= 3 && names >= 4);
    // Switched off again: no trace of it.
    CHECK(engine.set_config(read("tmc=0\n")).empty());
    for (const RdsGroup& group : take(engine, 100)) CHECK(type_of(group) == 0);
}

void only_the_full_profile_sends_them() {
    const RdsConfig config = read("tmc=1\ntmc_ltn=1\ntmc_message=1:101:+0:0:0\news=1\news_id=0AB\news_alarm=alarm\n"
                                  "ews_message=01:2222:3333\n");
    for (const RdsProfile profile : {RdsProfile::kBasic, RdsProfile::kAdvanced}) {
        RdsScheduler engine(profile);
        CHECK(engine.set_config(config).empty());
        // The alarm itself is a programme type, which every profile carries.
        for (const RdsGroup& group : take(engine, 100)) CHECK(type_of(group) == 0 && pty_of(group) == 31);
    }
}

void an_alarm_takes_the_programme_type_and_sends_its_warnings_at_once() {
    const std::string set = "pty=10\news=1\news_id=0AB\news_message=1F:2222:3333\news_message=02:4444:5555\n";
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(read(set)).empty());
    bool identified = false;
    for (const RdsGroup& group : take(engine, 100)) {
        CHECK(type_of(group) != 9 && pty_of(group) == 10);
        identified = identified || (type_of(group) == 1 && group.info[2] == 0x70AB);
    }
    CHECK(identified);
    CHECK(engine.set_config(read(set + "ews_alarm=alarm\n")).empty());
    const std::vector<RdsGroup> groups = take(engine, 40);
    CHECK(type_of(groups[0]) == 9 && low_of(groups[0]) == 0x1F && groups[0].info[2] == 0x2222 && groups[0].info[3] == 0x3333);
    int warnings = 0;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        CHECK(pty_of(groups[i]) == 31);
        CHECK((type_of(groups[i]) == 9) == (i % 4 == 0));
        warnings += type_of(groups[i]) == 9 ? 1 : 0;
    }
    CHECK(warnings == 10);
    CHECK(groups[4].info[2] == 0x4444);
    CHECK(engine.set_config(read(set + "ews_alarm=test\n")).empty());
    const RdsGroup test = *engine.next();
    CHECK(type_of(test) == 9 && pty_of(test) == 30);
    CHECK(engine.set_config(read(set)).empty());
    for (const RdsGroup& group : take(engine, 40)) CHECK(type_of(group) != 9 && pty_of(group) == 10);
}

void broken_settings_are_refused() {
    CHECK(refused("tmc=1\n", "tmc_invalid"));  // no location table
    CHECK(refused("tmc_gap=4\n", "tmc_invalid"));
    CHECK(refused("tmc_repeat=0\n", "tmc_invalid"));
    CHECK(refused("tmc_scope=NN\n", "tmc_invalid"));
    CHECK(refused("tmc_scope=\n", "tmc_invalid"));
    CHECK(refused("tmc_sid=64\n", "tmc_invalid"));
    CHECK(refused("tmc_provider=NINE CHAR\n", "tmc_invalid"));
    CHECK(refused("tmc_message=0:101:+0:0:0\n", "tmc_message_invalid"));
    CHECK(refused("tmc_message=1:2048:+0:0:0\n", "tmc_message_invalid"));
    CHECK(refused("tmc_message=1:101:+8:0:0\n", "tmc_message_invalid"));
    CHECK(refused("tmc_message=1:101:+0:0:0:12=1\n", "tmc_message_invalid"));  // reserved label
    CHECK(refused("tmc_message=1:101:+0:0:0:3=32\n", "tmc_message_invalid"));  // five bits
    CHECK(refused("tmc_message=1:101:+0:0:0:10=1:10=1:10=1:10=1:10=1:10=1\n", "tmc_message_invalid"));  // over 112 bits
    CHECK(refused("tmc=1\ntmc_ltn=1\nfree_group=8A:00:0000:0000\n", "free_group_invalid"));
    CHECK(refused("ews=1\noda=9A:1234:0000\n", "oda_invalid"));
    CHECK(!rds_parse(std::string(kStation) + "tmc_message=1:101:0:0:0\n").ok);
    CHECK(!rds_parse(std::string(kStation) + "ews_alarm=on\n").ok);
    CHECK(!rds_parse(std::string(kStation) + "ews_id=12\n").ok);
    CHECK(!rds_parse(std::string(kStation) + "ews_message=20:0000:0000\n").ok);
}

struct Kept : RdsStore {
    std::string text;
    bool load(std::string& out) override {
        out = text;
        return true;
    }
    bool save(const std::string& value) override {
        text = value;
        return true;
    }
};

void a_restart_does_not_bring_a_warning_back() {
    Kept store;
    store.text = std::string(kStation) + "ews=1\news_alarm=alarm\n";
    RdsScheduler engine(RdsProfile::kFull);
    RdsOrders orders(engine, store);
    CHECK(orders.restore());
    CHECK(engine.config().ews.on && engine.config().ews.alarm == RdsAlarm::kOff && pty_of(*engine.next()) == 0);
}

void a_warning_ends_by_itself_when_its_time_runs_out() {
    const std::string set = "pty=10\news=1\news_message=00:0000:0000\n";
    const std::string alarm = set + "ews_alarm=alarm\n";
    CHECK(read(set).ews.max_min == 30);
    CHECK(refused("ews_max_min=-1\n", "ews_invalid"));
    CHECK(refused("ews_max_min=1441\n", "ews_invalid"));
    CHECK(rds_ews_groups(read(set + "ews_max_min=1\n").ews) == 685);
    RdsScheduler engine(RdsProfile::kFull);
    CHECK(engine.set_config(read(alarm + "ews_max_min=1\n")).empty());
    for (const RdsGroup& group : take(engine, 400)) CHECK(pty_of(group) == 31);
    // The same settings again, as the timetable repeats them, give no more time.
    CHECK(engine.set_config(read(alarm + "ews_max_min=1\n")).empty());
    for (const RdsGroup& group : take(engine, 285)) CHECK(pty_of(group) == 31);
    for (const RdsGroup& group : take(engine, 40)) CHECK(type_of(group) != 9 && pty_of(group) == 10);
    CHECK(engine.warning_expired() && engine.config().ews.alarm == RdsAlarm::kOff);
    CHECK(engine.set_config(read(alarm + "ews_max_min=1\n")).empty());
    for (const RdsGroup& group : take(engine, 8)) CHECK(pty_of(group) == 10);
    // New settings of the station start it again.
    engine.rearm_warning();
    CHECK(engine.set_config(read(alarm + "ews_max_min=1\n")).empty());
    CHECK(pty_of(*engine.next()) == 31 && !engine.warning_expired());
    CHECK(engine.set_config(read(set)).empty());
    CHECK(engine.set_config(read(alarm + "ews_max_min=0\n")).empty());
    for (const RdsGroup& group : take(engine, 2000)) CHECK(pty_of(group) == 31);
}

}  // namespace

int main() {
    the_features_are_off_from_the_factory();
    a_single_group_message();
    a_message_of_several_groups();
    the_announcement_and_the_provider();
    the_engine_announces_and_repeats_the_messages();
    only_the_full_profile_sends_them();
    an_alarm_takes_the_programme_type_and_sends_its_warnings_at_once();
    broken_settings_are_refused();
    a_restart_does_not_bring_a_warning_back();
    a_warning_ends_by_itself_when_its_time_runs_out();
    return check_result();
}
