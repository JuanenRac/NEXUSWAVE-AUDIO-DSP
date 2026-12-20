// NEXUSWAVE-AUDIO-DSP - the one assertion the host tests use.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#pragma once

#include <cstdio>

static int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

static inline int check_result() {
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
