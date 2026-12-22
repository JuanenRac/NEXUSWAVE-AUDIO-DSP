// NEXUSWAVE-AUDIO-DSP - tests of the RDS groups and of their modulation.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cmath>
#include <string>

#include "../core/rds_modulator.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static std::string utf8(char32_t character) {
    std::string bytes;
    if (character < 0x80) {
        bytes += static_cast<char>(character);
    } else if (character < 0x800) {
        bytes += static_cast<char>(0xC0 | (character >> 6));
        bytes += static_cast<char>(0x80 | (character & 0x3F));
    } else {
        bytes += static_cast<char>(0xE0 | (character >> 12));
        bytes += static_cast<char>(0x80 | ((character >> 6) & 0x3F));
        bytes += static_cast<char>(0x80 | (character & 0x3F));
    }
    return bytes;
}

static void test_character_table() {
    int characters = 0;
    for (unsigned code = 0; code <= 0xFF; ++code) {
        const char32_t character = rds_character(static_cast<std::uint8_t>(code));
        if (character == 0) {
            CHECK(code < 0x20 || code == 0x7F || code == 0xFF);
            continue;
        }
        ++characters;
        std::string codes;
        CHECK(rds_encode_text(utf8(character), 1, codes).ok());
        CHECK(codes.size() == 1 && static_cast<unsigned char>(codes[0]) == code);
    }
    CHECK(characters == 222);
    // Positions read in the code table of the standard: column times 16 plus row.
    const struct {
        char32_t character;
        unsigned code;
    } expected[] = {{U'A', 0x41},    {U'z', 0x7A},    {0x00E1, 0x80}, {0x00D1, 0x8A}, {0x00C7, 0x8B}, {0x00DF, 0x8D},
                    {0x03B2, 0x8D},  {0x00A1, 0x8E},  {0x00FC, 0x99}, {0x00F1, 0x9A}, {0x00E7, 0x9B}, {0x00AA, 0xA0},
                    {0x20AC, 0xA9},  {0x0024, 0xAB},  {0x00BA, 0xB0}, {0x00BF, 0xB9}, {0x00B0, 0xBB}, {0x00C1, 0xC0},
                    {0x00DC, 0xD9},  {0x00E3, 0xF0},  {0x00F5, 0xF6}, {0x0167, 0xFE}, {0x00A4, 0x24}};
    for (const auto& entry : expected) {
        std::uint8_t code = 0;
        CHECK(rds_code_of(entry.character, code));
        CHECK(code == entry.code);
    }
}

static void test_refused_characters() {
    for (const char32_t character : {0x00U, 0x0AU, 0x0DU, 0x1FU, 0x5EU, 0x60U, 0x7EU, 0x7FU, 0xA0U, 0x0303U, 0x0410U, 0xFFFDU}) {
        std::uint8_t code = 7;
        CHECK(!rds_code_of(character, code));
        CHECK(code == 7);
    }
    std::string codes = "kept";
    // An n followed by a combining tilde is not the composed letter.
    RdsTextError error = rds_encode_text("Ma\x6E\xCC\x83\x61", 8, codes);
    CHECK(error.problem == RdsTextProblem::not_in_table);
    CHECK(error.position == 3 && error.character == 0x0303);
    CHECK(rds_text_error_message(error) == "character 4 (U+0303) is not in the RDS character table");
    error = rds_encode_text("\xF0\x9F\x8E\xB5", 8, codes);
    CHECK(error.problem == RdsTextProblem::not_in_table && error.character == 0x1F3B5);
    // Latin-1 byte, cut sequence, overlong, surrogate, past the last code point and a lone continuation.
    for (const char* bytes : {"a\xF1o", "a\xC3", "a\xC0\xAF", "a\xE0\x80\xAF", "a\xED\xA0\x80", "a\xF4\x90\x80\x80", "a\x80"}) {
        error = rds_encode_text(bytes, 8, codes);
        CHECK(error.problem == RdsTextProblem::not_utf8 && error.position == 1);
    }
    CHECK(rds_text_error_message(error) == "character 2 is not valid UTF-8");
    error = rds_encode_text("123456789", 8, codes);
    CHECK(error.problem == RdsTextProblem::too_long);
    CHECK(rds_text_error_message(error) == "the text is longer than 8 characters");
    CHECK(codes == "kept");
    CHECK(rds_text_error_message(RdsTextError{}).empty());
}

static void test_accented_programme_data() {
    RdsEncoder encoder;
    RdsTextError error;
    // Eight characters and sixteen bytes: the limit counts characters.
    std::string eight;
    for (int i = 0; i < 8; ++i) {
        eight += "\xC3\xB1";
    }
    CHECK(encoder.set_ps(eight, &error) && error.ok());
    CHECK(!encoder.set_ps(eight + "a", &error) && error.problem == RdsTextProblem::too_long);
    CHECK(!encoder.set_ps("a^b", &error) && error.character == '^');
    const RdsGroup name = encoder.next_group();
    CHECK(name[3] == 0x9A9A);  // the refused names changed nothing
    CHECK(encoder.set_radiotext("\xC2\xBF" "A\xC3\xB1o?", &error));
    // After the name it is the turn of the text.
    const RdsGroup text = encoder.next_group();
    CHECK(text[2] == 0xB941 && text[3] == 0x9A6F);
    std::string full;
    for (int i = 0; i < 64; ++i) {
        full += "\xC3\xA9";
    }
    CHECK(encoder.set_radiotext(full));
    CHECK(!encoder.set_radiotext(full + "e", &error) && error.problem == RdsTextProblem::too_long);
}

static void test_text_validation() {
    CHECK(rds_text_is_valid("NEXUS 1!"));
    CHECK(rds_text_is_valid("ca\xC3\xB1\x61"));
    CHECK(rds_text_is_valid("a$b"));
    CHECK(!rds_text_is_valid("a~b"));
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

static void test_reading_utf8_at_the_edges_of_each_length() {
    struct Case {
        const char* bytes;
        char32_t expected;
    };
    const Case valid[] = {{"\x7F", 0x7F},         {"\xC2\x80", 0x80},         {"\xDF\xBF", 0x7FF},
                          {"\xE0\xA0\x80", 0x800}, {"\xED\x9F\xBF", 0xD7FF},   {"\xEE\x80\x80", 0xE000},
                          {"\xEF\xBF\xBF", 0xFFFF}, {"\xF0\x90\x80\x80", 0x10000}, {"\xF4\x8F\xBF\xBF", 0x10FFFF}};
    for (const Case& entry : valid) {
        const std::string text = entry.bytes;
        std::size_t at = 0;
        char32_t character = 0;
        CHECK(rds_read_utf8(text, at, character));
        CHECK(character == entry.expected);
        CHECK(at == text.size());
    }
    const char* invalid[] = {"\xC1\xBF", "\xF5\x80\x80\x80", "\xF8\x88\x80\x80\x80", "\xE0\x9F\xBF", "\xF0\x8F\xBF\xBF",
                             "\xEE\x80", "\xF0\x90\x80", "\xE2\x28\xA1", "\xC3\x28", "\xBF"};
    for (const char* bytes : invalid) {
        const std::string text = bytes;
        std::size_t at = 0;
        char32_t character = 7;
        CHECK(!rds_read_utf8(text, at, character));
        CHECK(at == 0);
        CHECK(character == 7);
    }
}

static void test_reading_utf8_in_the_middle_of_a_text() {
    const std::string text = "a\xC3\xA9z";
    std::size_t at = 1;
    char32_t character = 0;
    CHECK(rds_read_utf8(text, at, character));
    CHECK(character == 0x00E9 && at == 3);
    CHECK(rds_read_utf8(text, at, character));
    CHECK(character == U'z' && at == 4);
}

static void test_text_length_limits() {
    std::string codes = "kept";
    CHECK(rds_encode_text("", 8, codes).ok());
    CHECK(codes.empty());
    CHECK(rds_encode_text("", 0, codes).ok());
    codes = "kept";
    RdsTextError error = rds_encode_text("a", 0, codes);
    CHECK(error.problem == RdsTextProblem::too_long && error.position == 0);
    CHECK(rds_text_error_message(error) == "the text is longer than 0 characters");
    CHECK(codes == "kept");
    CHECK(rds_encode_text("12345678", 8, codes).ok());
    CHECK(codes == "12345678");
    error = rds_encode_text("123456789", 8, codes);
    CHECK(error.problem == RdsTextProblem::too_long && error.position == 8);
    CHECK(codes == "12345678");
}

static void test_a_refused_text_leaves_the_codes_alone() {
    std::string codes = "kept";
    RdsTextError error = rds_encode_text("ab\xF0\x9F\x8E\xB5", 8, codes);
    CHECK(error.problem == RdsTextProblem::not_in_table && error.position == 2 && error.character == 0x1F3B5);
    CHECK(rds_text_error_message(error) == "character 3 (U+1F3B5) is not in the RDS character table");
    CHECK(codes == "kept");
    error = rds_encode_text("ab\xC2\x80", 8, codes);  // valid UTF-8, but U+0080 is not in the table
    CHECK(error.problem == RdsTextProblem::not_in_table && error.position == 2 && error.character == 0x80);
    CHECK(codes == "kept");
    error = rds_encode_text("abc\xFF", 8, codes);
    CHECK(error.problem == RdsTextProblem::not_utf8 && error.position == 3);
    CHECK(codes == "kept");
}

static void test_alternative_frequencies() {
    RdsEncoder encoder;
    CHECK(encoder.next_group()[2] == 0xE0CD);
    const std::uint16_t list[] = {876, 995, 1079};
    CHECK(encoder.set_alternative_frequencies(list, 3));
    CHECK(encoder.next_group()[2] == 0xE301);  // 227: three follow, then 87.6 MHz
    CHECK(encoder.next_group()[2] == 0x78CC);  // 99.5 and 107.9 MHz
    CHECK(encoder.next_group()[2] == 0xE301);
    const std::uint16_t low[] = {875};
    const std::uint16_t high[] = {1080};
    const std::uint16_t twice[] = {900, 900};
    CHECK(!encoder.set_alternative_frequencies(low, 1));
    CHECK(!encoder.set_alternative_frequencies(high, 1));
    CHECK(!encoder.set_alternative_frequencies(twice, 2));
    CHECK(!encoder.set_alternative_frequencies(nullptr, 1));
    CHECK(encoder.next_group()[2] == 0x78CC);  // the refused lists changed nothing
    std::uint16_t many[26];
    for (int i = 0; i < 26; ++i) {
        many[i] = static_cast<std::uint16_t>(876 + i);
    }
    CHECK(!encoder.set_alternative_frequencies(many, 26));
    CHECK(encoder.set_alternative_frequencies(many, 25));
    CHECK((encoder.next_group()[2] >> 8) == 249);
    for (int i = 0; i < 12; ++i) {
        encoder.next_group();
    }
    CHECK((encoder.next_group()[2] >> 8) == 249);  // 13 pairs, then again from the start
    CHECK(encoder.set_alternative_frequencies(nullptr, 0));
    CHECK(encoder.next_group()[2] == 0xE0CD);
}

static void test_clock_time_group() {
    RdsEncoder encoder;
    RdsIdentity identity;
    identity.pi = 0xE123;
    identity.pty = 10;
    CHECK(encoder.set_identity(identity));
    RdsClockTime time;
    time.modified_julian_day = 98765;  // above 15 bits, so that both spare bits of block B are exercised
    time.hour = 23;
    time.minute = 59;
    time.local_offset = -5;
    CHECK(encoder.set_clock_time(time));
    const RdsGroup group = encoder.next_group();
    CHECK(group[0] == 0xE123);
    CHECK((group[1] >> 11) == 8);  // group 4, version A
    CHECK(((group[1] >> 5) & 0x1F) == 10);
    const std::uint32_t day = (static_cast<std::uint32_t>(group[1] & 3) << 15) | (group[2] >> 1);
    CHECK(day == 98765);
    CHECK((((group[2] & 1) << 4) | (group[3] >> 12)) == 23);
    CHECK(((group[3] >> 6) & 0x3F) == 59);
    CHECK(((group[3] >> 5) & 1) == 1);
    CHECK((group[3] & 0x1F) == 5);
    CHECK((encoder.next_group()[1] >> 12) == 0);  // sent once
    time.hour = 24;
    CHECK(!encoder.set_clock_time(time));
    time.hour = 0;
    time.minute = 60;
    CHECK(!encoder.set_clock_time(time));
    time.minute = 0;
    time.local_offset = 29;
    CHECK(!encoder.set_clock_time(time));
    time.local_offset = 0;
    time.modified_julian_day = 0x20000;
    CHECK(!encoder.set_clock_time(time));
    CHECK((encoder.next_group()[1] >> 12) == 0);
}

int main() {
    test_alternative_frequencies();
    test_clock_time_group();
    test_text_validation();
    test_character_table();
    test_refused_characters();
    test_accented_programme_data();
    test_ps_groups();
    test_radiotext_groups_alternate_with_ps();
    test_group_bits();
    test_shaped_symbol();
    test_modulator_never_goes_beyond_full_scale();
    test_reading_utf8_at_the_edges_of_each_length();
    test_reading_utf8_in_the_middle_of_a_text();
    test_text_length_limits();
    test_a_refused_text_leaves_the_codes_alone();
    return check_result();
}
