"""NEXUSWAVE-AUDIO-DSP - Python reference model of the composite sample and the RDS checkword.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import math


def mpx_sample(left: float, right: float, phase: float, sum_gain: float = 0.9, diff_gain: float = 0.9,
               pilot_gain: float = 0.1) -> float:
    return (sum_gain * 0.5 * (left + right) + diff_gain * 0.5 * (left - right) * math.sin(2 * phase)
            + pilot_gain * math.sin(phase))


def rds_checkword(information: int, offset: int) -> int:
    remainder = information << 10
    for bit in range(25, 9, -1):
        if remainder & (1 << bit):
            remainder ^= 0x5B9 << (bit - 10)
    return (remainder ^ offset) & 0x3FF
