"""NEXUSWAVE-AUDIO-DSP - measures a composite signal: tones, pilot, stereo and the RDS data.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

Written from the public standards (ITU-R BS.450, IEC 62106) and independent of the C++ generator, so that each one checks the
other. Standard library only. An amplitude of 1.0 stands for 75 kHz of deviation.
"""
from __future__ import annotations

import array
import cmath
import math
import sys

from mpx_reference import rds_checkword

PILOT_HZ = 19000.0
BIT_PILOT_CYCLES = 16
BIT_RATE = PILOT_HZ / BIT_PILOT_CYCLES
OFFSETS = {"A": 0x0FC, "B": 0x198, "C": 0x168, "C'": 0x350, "D": 0x1B4}
# Basic RDS character set (IEC 62106, code table E.1) from code 0x20, sixteen codes to a line. Written here on its own, so that
# it checks the table of the generator.
G0 = (
    " !\"#\u00a4%&'()*+,-./"
    "0123456789:;<=>?"
    "@ABCDEFGHIJKLMNO"
    "PQRSTUVWXYZ[\\]\u2015_"
    "\u2016abcdefghijklmno"
    "pqrstuvwxyz{|}\u00af\ufffd"
    "áàéèíìóòúùÑÇŞß¡Ĳ"
    "âäêëîïôöûüñçşǧıĳ"
    "ªα©‰Ǧěňőπ€£$←↑→↓"
    "º¹²³±İńűµ¿÷°¼½¾§"
    "ÁÀÉÈÍÌÓÒÚÙŘČŠŽÐĿ"
    "ÂÄÊËÎÏÔÖÛÜřčšžđŀ"
    "ÃÅÆŒŷÝÕØÞŊŔĆŚŹŦð"
    "ãåæœŵýõøþŋŕćśźŧ\ufffd"
)


def rds_text(codes) -> str:
    """Characters of a run of RDS codes. The carriage return ends a RadioText; anything else outside the table is marked."""
    return "".join("\r" if code == 0x0D else G0[code - 0x20] if code >= 0x20 else "\ufffd" for code in codes)


def load(path) -> list[float]:
    values = array.array("f")
    with open(path, "rb") as stream:
        values.frombytes(stream.read())
    if sys.byteorder != "little":
        values.byteswap()
    return values.tolist()


def tone(samples, rate: float, frequency: float) -> complex:
    """Amplitude and phase of one component: a*sin(2*pi*f*n/rate + p) gives a*exp(1j*p). Use whole cycles."""
    step = cmath.exp(-2j * math.pi * frequency / rate)
    turn = 1 + 0j
    total = 0j
    for index, value in enumerate(samples):
        total += value * turn
        turn *= step
        if index % 4096 == 4095:
            turn /= abs(turn)
    return 2j * total / len(samples)


def level(samples, rate: float, frequency: float) -> float:
    return abs(tone(samples, rate, frequency))


def decibels(ratio: float) -> float:
    return 20 * math.log10(max(ratio, 1e-12))


def pilot(samples, rate: float, start: int) -> tuple[float, float, float]:
    """Level, phase at sample 0 and frequency of the pilot, from samples[start:]."""
    body = samples[start:]
    half = len(body) // 2
    first = tone(body[:half], rate, PILOT_HZ)
    second = tone(body[half:], rate, PILOT_HZ)
    # The phase that the second half gained over the nominal frequency gives the frequency error.
    expected = 2 * math.pi * PILOT_HZ * half / rate
    drift = cmath.phase(second / (first * cmath.exp(1j * expected)))
    frequency = PILOT_HZ + drift * rate / (2 * math.pi * half)
    whole = tone(body, rate, PILOT_HZ)
    phase = cmath.phase(whole) - 2 * math.pi * PILOT_HZ * start / rate
    return abs(whole), phase % (2 * math.pi), frequency


def stereo_levels(samples, rate: float, frequency: float, start: int, pilot_phase: float, audio_gain: float) -> tuple[float, float]:
    """Levels of one audio frequency in the decoded left and right channels, as a receiver locked to the pilot sees them."""
    body = samples[start:]
    reference = [2 * math.sin(2 * (2 * math.pi * PILOT_HZ * (start + n) / rate + pilot_phase)) for n in range(len(body))]
    mono = tone(body, rate, frequency)
    side = tone([value * carrier for value, carrier in zip(body, reference)], rate, frequency)
    return abs(mono + side) / audio_gain, abs(mono - side) / audio_gain


def _shape(time: float) -> float:
    denominator = 1 - 64 * time * time
    return math.pi / 4 if abs(denominator) < 1e-9 else math.cos(4 * math.pi * time) / denominator


def _symbol(time: float) -> float:
    return _shape(time + 0.25) - _shape(time - 0.25)


def rds_bits(samples, rate: float, pilot_phase: float, quadrature: bool = True) -> list[int]:
    """Demodulates the 57 kHz subcarrier with a filter matched to the biphase symbol and undoes the differential coding."""
    step = 2 * math.pi * PILOT_HZ / rate
    carrier = math.cos if quadrature else math.sin
    mixed = [value * carrier(3 * (step * n + pilot_phase)) for n, value in enumerate(samples)]
    bit = rate / BIT_RATE
    # The template spans two bits on each side of the centre of the symbol.
    half = int(2 * bit)
    template = [_symbol(k / bit) for k in range(-half, half + 1)]
    # Bit periods start every 16 pilot cycles from some cycle that the receiver does not know.
    first_zero = ((-pilot_phase) % (2 * math.pi)) / step

    def correlate(centre: float) -> float:
        low = int(round(centre)) - half
        if low < 0 or low + len(template) > len(mixed):
            return 0.0
        return sum(a * b for a, b in zip(template, mixed[low:low + len(template)]))

    def centres(shift: int, count: int | None = None):
        position = first_zero + shift * rate / PILOT_HZ / 2 + bit / 2
        produced = 0
        while position + half < len(mixed) and (count is None or produced < count):
            if position - half >= 0:
                yield position
                produced += 1
            position += bit

    best = max(range(2 * BIT_PILOT_CYCLES), key=lambda shift: sum(abs(correlate(c)) for c in centres(shift, 120)))
    received = [1 if correlate(c) > 0 else 0 for c in centres(best)]
    return [a ^ b for a, b in zip(received[1:], received)]


def _word(bits, at: int) -> int:
    value = 0
    for bit in bits[at:at + 26]:
        value = (value << 1) | bit
    return value


def _block(bits, at: int, name: str) -> int | None:
    word = _word(bits, at)
    information = word >> 10
    return information if rds_checkword(information, OFFSETS[name]) == word & 0x3FF else None


def rds_groups(bits) -> tuple[list[list[int]], int]:
    """Finds the group boundary and returns the groups that check, and how many after it did not."""
    start = None
    for at in range(len(bits) - 207):
        if all(_block(bits, at + 26 * i, name) is not None for i, name in enumerate("ABCDABCD")):
            start = at
            break
    if start is None:
        return [], 0
    groups, bad = [], 0
    for at in range(start, len(bits) - 103, 104):
        group = [_block(bits, at + 26 * i, name) for i, name in enumerate("ABCD")]
        # A group of version B (bit 11 of block B) has offset C' in its third block.
        if group[1] is not None and group[1] >> 11 & 1:
            group[2] = _block(bits, at + 52, "C'")
        if None in group:
            bad += 1
        else:
            groups.append(group)
    return groups, bad


def rds_programme(groups) -> dict:
    """PI, PTY, TP, PS, RadioText, alternative frequencies and clock time carried by the 0A, 2A and 4A groups.
    The last two are in the result only when the signal carries them."""
    found = {"pi": None, "pty": None, "tp": None, "stereo": None, "ps": None, "radiotext": None}
    name, text = {}, {}
    for a, b, c, d in groups:
        found.update(pi=a, tp=bool(b >> 10 & 1), pty=b >> 5 & 0x1F)
        kind = b >> 11
        if kind == 0:
            # Codes 1 to 204 are 87.6 to 107.9 MHz, here in units of 100 kHz; 205 fills and 224 to 249 count the list.
            for code in (c >> 8, c & 0xFF):
                if 1 <= code <= 204 and 875 + code not in found.get("frequencies", []):
                    found.setdefault("frequencies", []).append(875 + code)
            segment = b & 3
            name[segment] = rds_text([d >> 8, d & 0xFF])
            if segment == 3:
                found["stereo"] = bool(b >> 2 & 1)
        elif kind == 8:  # group type 4, version A
            offset = d & 0x1F
            found["clock"] = {"day": (b & 3) << 15 | c >> 1, "hour": (c & 1) << 4 | d >> 12, "minute": d >> 6 & 0x3F,
                              "offset": -offset if d >> 5 & 1 else offset}
        elif kind == 4:  # group type 2, version A
            text[b & 0xF] = rds_text([c >> 8, c & 0xFF, d >> 8, d & 0xFF])
    if len(name) == 4:
        found["ps"] = "".join(name[i] for i in range(4))
    joined = ""
    for segment in range(16):
        if segment not in text:
            break
        joined += text[segment]
        if "\r" in joined or segment == 15:
            found["radiotext"] = joined.split("\r")[0]
            break
    return found


def _frequency(code: int) -> int | None:
    """Tenths of MHz of an alternative frequency code, or None for a filler or a count."""
    return 875 + code if 1 <= code <= 204 else None


def rds_switches(groups) -> dict:
    """TA, music/speech and the four bits of the decoder identification of the 0A groups."""
    found, bits = {}, {}
    for _, b, _, _ in groups:
        if b >> 11 == 0:
            found.update(ta=bool(b >> 4 & 1), music=bool(b >> 3 & 1))
            bits[b & 3] = b >> 2 & 1
    if len(bits) == 4:
        found["di"] = sum(bits[segment] << (3 - segment) for segment in range(4))
    return found


def rds_networks(groups) -> dict:
    """The other networks announced by the groups 14A and 14B, by their PI."""
    networks = {}
    for _, b, c, d in groups:
        kind = b >> 11
        if kind not in (28, 29):  # 14A and 14B
            continue
        other = networks.setdefault(d, {"tp": False, "name": {}, "frequencies": [], "mapped": [], "switches": []})
        other["tp"] = bool(b >> 4 & 1)
        if kind == 29:
            other["switches"].append(bool(b >> 3 & 1))
            continue
        variant = b & 0xF
        if variant <= 3:
            other["name"][variant] = rds_text([c >> 8, c & 0xFF])
        elif variant == 4:
            for code in (c >> 8, c & 0xFF):
                frequency = _frequency(code)
                if frequency is not None and frequency not in other["frequencies"]:
                    other["frequencies"].append(frequency)
        elif 5 <= variant <= 8:
            pair = (_frequency(c >> 8), _frequency(c & 0xFF))
            if pair not in other["mapped"]:
                other["mapped"].append(pair)
        elif variant == 13:
            other.update(pty=c >> 11, ta=bool(c & 1))
    for other in networks.values():
        name = other.pop("name")
        other["ps"] = "".join(name[i] for i in range(4)) if len(name) == 4 else None
    return networks


def rds_station(groups) -> dict:
    """What the groups 1A, 10A, 15A, 3A and 11A say: country and language codes, programme type name, long name and the
    RadioText Plus tags. Only what the signal carries is in the result."""
    found, name, long_name, plus_groups = {}, {}, {}, set()
    for _, b, c, d in groups:
        kind, version_b = b >> 12, b >> 11 & 1
        if version_b:
            continue
        if kind == 1:
            variant = c >> 12 & 7
            if variant == 0:
                found["ecc"] = c & 0xFF
            elif variant == 3:
                found["lic"] = c & 0xFFF
        elif kind == 10:
            name[b & 1] = rds_text([c >> 8, c & 0xFF, d >> 8, d & 0xFF])
        elif kind == 15:
            long_name[b & 7] = bytes([c >> 8, c & 0xFF, d >> 8, d & 0xFF])
        elif kind == 3 and d == 0x4BD7:
            plus_groups.add(b & 0x1F)
        elif b >> 11 in plus_groups:
            # Content types of six bits, starts of six, lengths of six and five.
            tags = ((b & 7) << 3 | c >> 13, c >> 7 & 0x3F, c >> 1 & 0x3F), ((c & 1) << 5 | d >> 11, d >> 5 & 0x3F, d & 0x1F)
            found["rtplus"] = {"toggle": b >> 4 & 1, "running": b >> 3 & 1,
                               "tags": [(kind_, start, more + 1) for kind_, start, more in tags if kind_]}
    if len(name) == 2:
        found["ptyn"] = name[0] + name[1]
    joined = b""
    for segment in range(8):
        if segment not in long_name:
            break
        joined += long_name[segment]
        if b"\r" in joined or segment == 7:
            found["long_ps"] = joined.split(b"\r")[0].decode("utf-8")
            break
    return found
