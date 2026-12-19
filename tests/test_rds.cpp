// NEXUSWAVE-AUDIO-DSP - tests of the RDS groups and of their modulation.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.

#include <cmath>
#include <string>

#include "../core/rds_modulator.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static void test_text_validation() {
    CHECK(rds_text_is_valid("NEXUS 1!"));
    CHECK(!rds_text_is_valid("ca\xC3\xB1\x61"));
    CHECK(!rds_text_is_valid("a$b"));
    CHECK(!rds_text_is_valid("line\n"));
    RdsEncoder encoder;
    CHECK(!encoder.set_ps("NINE CHAR"));
    CHECK(!encoder.set_radiotext(std::string(65, 'a')));
    RdsIdentity identity;
    identity.pty = 32;
    CHECK(!encoder.set_identity(identity));
}

static void test_ps_groups() {
    RdsEncoder encoder;
    RdsIdentity identity;
    identity.pi = 0xE123;
    identity.pty = 10;
    identity.tp = true;
    CHECK(encoder.set_identity(identity));
    CHECK(encoder.set_ps("NEXUS"));
    const char expected[] = "NEXUS   ";
    for (int segment = 0; segment < 4; ++segment) {
        const RdsGroup group = encoder.next_group();
        CHECK(group[0] == 0xE123);
        CHECK((group[1] >> 11) == 0);             // group 0, version A
        CHECK(((group[1] >> 10) & 1) == 1);       // TP
        CHECK(((group[1] >> 5) & 0x1F) == 10);    // PTY
        CHECK(((group[1] >> 3) & 1) == 1);        // music
        CHECK((group[1] & 3) == segment);
        CHECK(((group[1] >> 2) & 1) == (segment == 3 ? 1 : 0));  // stereo bit of the decoder information
        CHECK(group[2] == 0xE0CD);
        CHECK(static_cast<char>(group[3] >> 8) == expected[segment * 2]);
        CHECK(static_cast<char>(group[3] & 0xFF) == expected[segment * 2 + 1]);
    }
}

static void test_radiotext_groups_alternate_with_ps() {
    RdsEncoder encoder;
    CHECK(encoder.set_radiotext("Hello"));
    std::string text;
    int flag = -1;
    for (int i = 0; i < 4; ++i) {
        const RdsGroup group = encoder.next_group();
        if (i % 2 == 0) {
            CHECK((group[1] >> 12) == 0);
            continue;
        }
        CHECK((group[1] >> 12) == 2);
        CHECK((group[1] & 0xF) == i / 2);
        flag = (group[1] >> 4) & 1;
        for (int block = 2; block < 4; ++block) {
            text += static_cast<char>(group[static_cast<std::size_t>(block)] >> 8);
            text += static_cast<char>(group[static_cast<std::size_t>(block)] & 0xFF);
        }
    }
    CHECK(text == "Hello\r  ");
    // The same text keeps the A/B flag, a different one flips it and starts again at segment 0.
    CHECK(encoder.set_radiotext("Hello"));
    CHECK(encoder.set_radiotext("Other"));
    encoder.next_group();
    const RdsGroup changed = encoder.next_group();
    CHECK((changed[1] & 0xF) == 0);
    CHECK(((changed[1] >> 4) & 1) != flag);
    // An empty text goes back to 0A alone.
    CHECK(encoder.set_radiotext(""));
    CHECK((encoder.next_group()[1] >> 12) == 0);
    CHECK((encoder.next_group()[1] >> 12) == 0);
}

static void test_group_bits() {
    const RdsGroup group{0x1234, 0x0000, 0xE0CD, 0x4142};
    const RdsBits bits = rds_group_bits(group);
    const std::uint16_t offsets[4] = {kRdsOffsetA, kRdsOffsetB, kRdsOffsetC, kRdsOffsetD};
    for (std::size_t block = 0; block < 4; ++block) {
        std::uint32_t word = 0;
        for (std::size_t i = 0; i < 26; ++i) {
            word = (word << 1) | bits[block * 26 + i];
        }
        CHECK((word >> 10) == group[block]);
        CHECK((word & 0x3FF) == rds_checkword(group[block], offsets[block]));
    }
}

static void test_shaped_symbol() {
    // The limit value at the singular points joins the curve around them.
    CHECK(std::fabs(rds_shaping_impulse(0.125) - rds_shaping_impulse(0.1250001)) < 1.0e-5);
    CHECK(std::fabs(rds_shaping_impulse(0.0) - 1.0) < 1.0e-12);
    // A biphase symbol is odd around its centre, so it carries no constant component.
    CHECK(std::fabs(rds_symbol(0.0)) < 1.0e-12);
    CHECK(std::fabs(rds_symbol(0.3) + rds_symbol(-0.3)) < 1.0e-12);
}

static void test_modulator_never_goes_beyond_full_scale() {
    RdsEncoder encoder;
    encoder.set_ps("PEAK");
    encoder.set_radiotext("The quick brown fox jumps over the lazy dog 0123456789");
    RdsModulator modulator;
    double highest = 0.0;
    for (int bit = 0; bit < 5000; ++bit) {
        modulator.next_bit(encoder);
        for (int step = 0; step < 100; ++step) {
            const double value = std::fabs(modulator.value(step / 100.0));
            highest = value > highest ? value : highest;
        }
    }
    CHECK(highest <= 1.0 + 1.0e-9);
    CHECK(highest > 0.85);
}

int main() {
    test_text_validation();
    test_ps_groups();
    test_radiotext_groups_alternate_with_ps();
    test_group_bits();
    test_shaped_symbol();
    test_modulator_never_goes_beyond_full_scale();
    return check_result();
}
