// NEXUSWAVE-AUDIO-DSP - limit and failure tests of the status of the audio chain: exact edges of every field, values that are
// not numbers, characters at the edges of the allowed range, the shape of the text and what a refused status leaves alone.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

#include "../core/chain_status.hpp"
#include "check.hpp"

using namespace nexuswave::dsp;

static ChainStatus sample() {
    ChainStatus status;
    status.node_id = "ip-mpx-1";
    status.level_dbfs = -12.5;
    status.clock_drift_ppm = 3.2;
    status.rtp_received = 100;
    status.rtp_lost = 1;
    status.rtp_reordered = 2;
    status.limiter_enabled = true;
    status.limiter_active = false;
    status.rds_pi = "C0DE";
    status.rds_ps = "NEXUS";
    status.updated_ms = 1700000000000ULL;
    return status;
}

static bool has(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

static void node_id_edges() {
    ChainStatus status = sample();
    const char* valid[] = {"a", "0", "9x", "a-", "a-b", "ab-0-9", "z"};
    for (const char* id : valid) {
        status.node_id = id;
        CHECK(chain_node_id_is_valid(id));
        CHECK(chain_status_is_valid(status));
    }
    CHECK(chain_node_id_is_valid(std::string(63, 'a')));
    CHECK(!chain_node_id_is_valid(std::string(64, 'a')));
    CHECK(!chain_node_id_is_valid(std::string(1000, 'a')));
    CHECK(chain_node_id_is_valid("a" + std::string(61, '-') + "b"));

    const char* invalid[] = {"-", "-a", "--", "A", "aB", "a_b", "a b", "a.b", "a/b", "a\n", "\na", "a\r", "a\t", " a", "a ", "a\"b",
                             "\xC3\xA9", "a\xC3\xA9", "{", "`", "@", "[", ":", "/"};
    for (const char* id : invalid) {
        status.node_id = id;
        CHECK(!chain_node_id_is_valid(id));
        CHECK(!chain_status_is_valid(status));
    }
    // A zero byte inside the text is not a way to end it early.
    CHECK(!chain_node_id_is_valid(std::string("a\0b", 3)));
    CHECK(!chain_node_id_is_valid(std::string("\0", 1)));
    CHECK(!chain_node_id_is_valid(std::string("a\0", 2)));
}

static void level_edges() {
    ChainStatus status = sample();
    std::string json;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    status.level_dbfs = 0.0;
    CHECK(chain_status_is_valid(status));
    status.level_dbfs = -0.0;
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":0.00,"));
    CHECK(!has(json, "-0.00"));

    status.level_dbfs = std::nextafter(0.0, 1.0);
    CHECK(!chain_status_is_valid(status));
    status.level_dbfs = std::nextafter(0.0, -1.0);
    CHECK(chain_status_is_valid(status));
    status.level_dbfs = 1.0e-9;
    CHECK(!chain_status_is_valid(status));

    status.level_dbfs = -1.0e6;
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":-1000000.00,"));
    status.level_dbfs = std::nextafter(-1.0e6, -inf);
    CHECK(!chain_status_is_valid(status));
    status.level_dbfs = -DBL_MAX;
    CHECK(!chain_status_is_valid(status));

    status.level_dbfs = inf;
    CHECK(!chain_status_is_valid(status));
    status.level_dbfs = -inf;
    CHECK(!chain_status_is_valid(status));
    status.level_dbfs = nan;
    CHECK(!chain_status_is_valid(status));
    status.level_dbfs = -nan;
    CHECK(!chain_status_is_valid(status));

    // Rounding to two decimals: the sign stays only when something is left to show.
    status.level_dbfs = -0.0049;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":0.00,"));
    status.level_dbfs = -0.006;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":-0.01,"));
    status.level_dbfs = -0.994;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":-0.99,"));
    status.level_dbfs = -0.996;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":-1.00,"));
    status.level_dbfs = -1.0e-300;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":0.00,"));
    status.level_dbfs = -120.0;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"level_dbfs\":-120.00,"));
}

static void drift_edges() {
    ChainStatus status = sample();
    std::string json;
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    status.clock_drift_ppm = 1.0e6;
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":1000000.00,"));
    status.clock_drift_ppm = -1.0e6;
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":-1000000.00,"));

    status.clock_drift_ppm = std::nextafter(1.0e6, inf);
    CHECK(!chain_status_is_valid(status));
    status.clock_drift_ppm = std::nextafter(-1.0e6, -inf);
    CHECK(!chain_status_is_valid(status));
    status.clock_drift_ppm = DBL_MAX;
    CHECK(!chain_status_is_valid(status));
    status.clock_drift_ppm = inf;
    CHECK(!chain_status_is_valid(status));
    status.clock_drift_ppm = -inf;
    CHECK(!chain_status_is_valid(status));
    status.clock_drift_ppm = nan;
    CHECK(!chain_status_is_valid(status));

    status.clock_drift_ppm = 0.0;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":0.00,"));
    status.clock_drift_ppm = -0.0;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":0.00,"));
    status.clock_drift_ppm = 0.004;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":0.00,"));
    status.clock_drift_ppm = 0.006;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":0.01,"));
    status.clock_drift_ppm = 99.999;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":100.00,"));
    status.clock_drift_ppm = -99.999;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"clock_drift_ppm\":-100.00,"));
}

static void counter_edges() {
    std::string json;
    const std::uint64_t over = kChainCounterMax + 1;
    const std::uint64_t top = std::numeric_limits<std::uint64_t>::max();

    for (int field = 0; field < 4; ++field) {
        ChainStatus status = sample();
        std::uint64_t* target = field == 0   ? &status.rtp_received
                                : field == 1 ? &status.rtp_lost
                                : field == 2 ? &status.rtp_reordered
                                             : &status.updated_ms;
        *target = 0;
        CHECK(chain_status_is_valid(status));
        *target = kChainCounterMax - 1;
        CHECK(chain_status_is_valid(status));
        *target = kChainCounterMax;
        CHECK(chain_status_is_valid(status));
        CHECK(chain_status_to_json(status, json));
        CHECK(has(json, "9007199254740991"));
        *target = over;
        CHECK(!chain_status_is_valid(status));
        *target = top;
        CHECK(!chain_status_is_valid(status));
        json = "kept";
        CHECK(!chain_status_to_json(status, json));
        CHECK(json == "kept");
    }

    ChainStatus status = sample();
    status.rtp_received = 0;
    status.rtp_lost = 0;
    status.rtp_reordered = 0;
    status.updated_ms = 0;
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"rtp\":{\"received\":0,\"lost\":0,\"reordered\":0}"));
    CHECK(has(json, ",\"updated_ms\":0}"));
    // A counter above the contract cannot hide behind a lower one.
    status.rtp_lost = over;
    status.rtp_received = kChainCounterMax;
    CHECK(!chain_status_is_valid(status));
}

static void limiter_flags() {
    ChainStatus status = sample();
    std::string json;
    const bool enabled[] = {false, true};
    const bool active[] = {false, true};
    for (const bool e : enabled) {
        for (const bool a : active) {
            status.limiter_enabled = e;
            status.limiter_active = a;
            const bool allowed = !(a && !e);
            CHECK(chain_status_is_valid(status) == allowed);
            json = "kept";
            CHECK(chain_status_to_json(status, json) == allowed);
            if (allowed) {
                CHECK(has(json, std::string("\"peak_limiter\":{\"enabled\":") + (e ? "true" : "false") +
                                    ",\"active\":" + (a ? "true" : "false") + "}"));
            } else {
                CHECK(json == "kept");
            }
        }
    }
}

static void programme_identification_edges() {
    ChainStatus status = sample();
    std::string json;
    const char* valid[] = {"0000", "FFFF", "0123", "9ABF", "A09F", "F0F0"};
    for (const char* pi : valid) {
        status.rds_pi = pi;
        CHECK(chain_status_is_valid(status));
        CHECK(chain_status_to_json(status, json));
        CHECK(has(json, std::string("\"pi\":\"") + pi + "\""));
    }
    // The character just before and just after each range of digits is not a digit.
    const char* invalid[] = {"",     "A",    "ABC",   "ABCDE", "C0DE\n", "\nC0DE", "C0D\n", "c0de", "C0dE", "ABCG", "GABC", "@ABC",
                             "ABC@", "/000", "000/",  ":000",  "000:",   " 000",   "000 ",  "0x00", "-123", "+123", "12 3", "\xC3\xA9" "AB"};
    for (const char* pi : invalid) {
        status.rds_pi = pi;
        CHECK(!chain_status_is_valid(status));
        json = "kept";
        CHECK(!chain_status_to_json(status, json));
        CHECK(json == "kept");
    }
    status.rds_pi = std::string("AB\0D", 4);
    CHECK(!chain_status_is_valid(status));
    status.rds_pi = std::string("ABCD\0", 5);
    CHECK(!chain_status_is_valid(status));
}

static void programme_service_name_edges() {
    ChainStatus status = sample();
    std::string json;

    status.rds_ps = "";
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"rds\":{\"pi\":\"C0DE\",\"ps\":\"\"}"));

    status.rds_ps = "12345678";
    CHECK(chain_status_is_valid(status));
    status.rds_ps = "123456789";
    CHECK(!chain_status_is_valid(status));

    // Edges of the printable range: 0x20 and 0x7E are in, 0x1F and 0x7F out; the byte 0x80 is a negative char on most machines.
    status.rds_ps = " ";
    CHECK(chain_status_is_valid(status));
    status.rds_ps = "~";
    CHECK(chain_status_is_valid(status));
    status.rds_ps = std::string(1, '\x1F');
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = std::string(1, '\x7F');
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = std::string(1, '\x80');
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = std::string(1, '\xFF');
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = std::string(1, '\0');
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = "\xC3\xB1";
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = "NEXUS\n";
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = "\nNEXUS";
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = "NE\tUS";
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = "NEXUS\r";
    CHECK(!chain_status_is_valid(status));
    // A bad character in the last place of a name of the full length is still found.
    status.rds_ps = std::string("1234567") + '\x7F';
    CHECK(!chain_status_is_valid(status));
    status.rds_ps = std::string("1234567") + '~';
    CHECK(chain_status_is_valid(status));

    // Quotes and backslashes are escaped one by one, also all eight together and at both ends.
    status.rds_ps = std::string(8, '"');
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    std::string escaped;
    for (int i = 0; i < 8; ++i) {
        escaped += "\\\"";
    }
    CHECK(has(json, "\"ps\":\"" + escaped + "\"}"));
    status.rds_ps = std::string(8, '\\');
    CHECK(chain_status_is_valid(status));
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"ps\":\"" + std::string(16, '\\') + "\"}"));
    status.rds_ps = "\\\"";
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"ps\":\"\\\\\\\"\"}"));
    // Characters that JSON does not need to escape are left as they are.
    status.rds_ps = "/<>&'{}[]";
    CHECK(!chain_status_is_valid(status));  // nine characters
    status.rds_ps = "/<>&'{}[";
    CHECK(chain_status_to_json(status, json));
    CHECK(has(json, "\"ps\":\"/<>&'{}[\"}"));
}

static void json_shape() {
    ChainStatus status = sample();
    std::string json = "old text that must go";
    CHECK(chain_status_to_json(status, json));
    CHECK(!has(json, "old text"));
    CHECK(json.front() == '{');
    CHECK(json.back() == '}');  // no line end after the object
    CHECK(json.find('\n') == std::string::npos);
    CHECK(json.find('\r') == std::string::npos);
    CHECK(json.find(' ') == std::string::npos);  // nothing between the tokens
    CHECK(json.find(',') != std::string::npos);

    // The same status always gives the same text.
    std::string again;
    CHECK(chain_status_to_json(status, again));
    CHECK(again == json);

    // An empty string that was refused is still empty.
    std::string empty;
    status.node_id = "";
    CHECK(!chain_status_to_json(status, empty));
    CHECK(empty.empty());

    // The order of the fields is the one of the contract.
    status = sample();
    CHECK(chain_status_to_json(status, json));
    const char* order[] = {"\"node_id\"", "\"level_dbfs\"", "\"clock_drift_ppm\"", "\"rtp\"", "\"peak_limiter\"", "\"rds\"", "\"updated_ms\""};
    std::size_t last = 0;
    for (const char* key : order) {
        const std::size_t at = json.find(key);
        CHECK(at != std::string::npos);
        CHECK(at >= last);
        last = at;
    }

    // A default status is not valid until it has a node and a programme identification.
    ChainStatus blank;
    CHECK(!chain_status_is_valid(blank));
    CHECK(blank.level_dbfs == kSilenceDbfs);
    CHECK(!blank.limiter_enabled);
    CHECK(!blank.limiter_active);
    ChainStatus minimal = blank;
    minimal.node_id = "n";
    minimal.rds_pi = "0000";
    CHECK(chain_status_is_valid(minimal));
    CHECK(chain_status_to_json(minimal, json));
    CHECK(json ==
          "{\"node_id\":\"n\",\"level_dbfs\":-120.00,\"clock_drift_ppm\":0.00,\"rtp\":{\"received\":0,\"lost\":0,\"reordered\":0},"
          "\"peak_limiter\":{\"enabled\":false,\"active\":false},\"rds\":{\"pi\":\"0000\",\"ps\":\"\"},\"updated_ms\":0}");
}

static void level_conversion_edges() {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    CHECK(level_to_dbfs(inf) == kSilenceDbfs);
    CHECK(level_to_dbfs(-inf) == kSilenceDbfs);
    CHECK(level_to_dbfs(nan) == kSilenceDbfs);
    CHECK(level_to_dbfs(-nan) == kSilenceDbfs);
    CHECK(level_to_dbfs(-0.0) == kSilenceDbfs);
    CHECK(level_to_dbfs(-DBL_MAX) == kSilenceDbfs);
    CHECK(level_to_dbfs(-DBL_MIN) == kSilenceDbfs);
    CHECK(level_to_dbfs(std::numeric_limits<double>::denorm_min()) == kSilenceDbfs);
    CHECK(level_to_dbfs(DBL_MIN) == kSilenceDbfs);
    CHECK(level_to_dbfs(1.0e-300) == kSilenceDbfs);
    CHECK(level_to_dbfs(1.0e-7) == kSilenceDbfs);
    CHECK(level_to_dbfs(DBL_MAX) == 0.0);
    CHECK(level_to_dbfs(1.0e6) == 0.0);
    CHECK(level_to_dbfs(std::nextafter(1.0, 2.0)) == 0.0);

    // Just below full scale it is a hair under zero, not zero.
    const double near_full = level_to_dbfs(std::nextafter(1.0, 0.0));
    CHECK(near_full <= 0.0 && near_full > -1.0e-9);
    // Known points, to a small tolerance.
    CHECK(std::fabs(level_to_dbfs(0.1) + 20.0) < 1.0e-9);
    CHECK(std::fabs(level_to_dbfs(1.0e-5) + 100.0) < 1.0e-9);
    CHECK(std::fabs(level_to_dbfs(0.5) + 6.020599913279624) < 1.0e-9);
    // The floor is a clamp: just above the silence level is within the range, never below it.
    const double low = level_to_dbfs(1.0e-6);
    CHECK(low >= kSilenceDbfs && low < kSilenceDbfs + 1.0e-6);
    // Monotonic across the range.
    double previous = level_to_dbfs(1.0e-7);
    for (double linear = 1.0e-6; linear < 1.0; linear *= 1.7) {
        const double now = level_to_dbfs(linear);
        CHECK(now >= previous);
        previous = now;
    }

    // Whatever a level meter gives, the value it converts to is accepted by the status.
    const double inputs[] = {nan, inf, -inf, 0.0, -0.0, -1.0, 1.0e-300, 1.0e-6, 0.25, 1.0, 5.0, DBL_MAX};
    for (const double linear : inputs) {
        ChainStatus status = sample();
        status.level_dbfs = level_to_dbfs(linear);
        std::string json;
        CHECK(chain_status_is_valid(status));
        CHECK(chain_status_to_json(status, json));
    }
}

int main() {
    node_id_edges();
    level_edges();
    drift_edges();
    counter_edges();
    limiter_flags();
    programme_identification_edges();
    programme_service_name_edges();
    json_shape();
    level_conversion_edges();
    return check_result();
}
