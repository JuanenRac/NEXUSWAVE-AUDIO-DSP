// NEXUSWAVE-AUDIO-DSP - tests of the core.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>

#include "../core/levels.hpp"
#include "../core/mpx.hpp"
#include "../core/rds_block.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

static void test_level_edges() {
    const float negative[2] = {-0.25F, -0.75F};
    CHECK(nexuswave::dsp::peak(negative, 2) == 0.75F);
    CHECK(nexuswave::dsp::peak(nullptr, 0) == 0.0F);
    CHECK(nexuswave::dsp::rms(nullptr, 0) == 0.0F);
    const float constant[3] = {0.5F, 0.5F, 0.5F};
    CHECK(std::fabs(nexuswave::dsp::rms(constant, 3) - 0.5F) < 1.0e-6F);
    const float square[2] = {1.0F, -1.0F};
    CHECK(nexuswave::dsp::rms(square, 2) == 1.0F);
    const float silence[4] = {0.0F, 0.0F, 0.0F, 0.0F};
    CHECK(nexuswave::dsp::peak(silence, 4) == 0.0F);
    CHECK(nexuswave::dsp::rms(silence, 4) == 0.0F);
}
int main() {
    test_level_edges();
    const float samples[4] = {0.5F, -1.0F, 0.0F, 0.5F};
    CHECK(nexuswave::dsp::peak(samples, 4) == 1.0F);
    CHECK(std::fabs(nexuswave::dsp::rms(samples, 4) - 0.6124F) < 0.001F);
    CHECK(nexuswave::dsp::rms(samples, 0) == 0.0F);
    CHECK(std::fabs(nexuswave::dsp::mpx_sample(1.0F, 1.0F, 0.0F) - 0.9F) < 0.0001F);
    CHECK(std::fabs(nexuswave::dsp::mpx_sample(0.0F, 0.0F, 1.5708F) - 0.1F) < 0.0001F);
    CHECK(nexuswave::dsp::rds_checkword(0, nexuswave::dsp::kRdsOffsetA) == nexuswave::dsp::kRdsOffsetA);
    CHECK(nexuswave::dsp::rds_checkword(1, 0) == 0x1B9);
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
