"""NEXUSWAVE-AUDIO-DSP - automatic measurements of the composite that the C++ generator writes (simulation on a PC).

Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.

Needs the program render_mpx, built with the host tests into build/tests. Without it the measurements are skipped, except in CI.
"""
import math
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "reference"))
import mpx_analyzer as analyzer

BUILD = ROOT / "build" / "tests"
NAMES = ("render_mpx", "render_mpx.exe")
PILOT = 0.09
RDS = 2 / 75
AUDIO = 1 - PILOT - RDS
# Samples skipped at the start while the filters fill.
SETTLE = 4800


def renderer():
    for folder in (BUILD, BUILD / "Debug", BUILD / "Release"):
        for name in NAMES:
            if (folder / name).is_file():
                return folder / name
    return None


def report(name: str, value: float, unit: str) -> None:
    print(f"MEASURED {name} = {value:.4f} {unit}", flush=True)


class MeasurementCase(unittest.TestCase):
    rate = 192000

    @classmethod
    def setUpClass(cls):
        cls.program = renderer()
        if cls.program is None:
            if os.environ.get("CI"):
                raise AssertionError("render_mpx is not built: the measurements did not run")
            raise unittest.SkipTest("render_mpx is not built")
        cls.folder = tempfile.TemporaryDirectory()

    @classmethod
    def tearDownClass(cls):
        cls.folder.cleanup()

    def render(self, *options, seconds=0.525):
        output = Path(self.folder.name) / "mpx.f32"
        command = [str(self.program), str(output), "--rate", str(self.rate), "--seconds", str(seconds), *map(str, options)]
        done = subprocess.run(command, check=True, capture_output=True, text=True, timeout=120)
        self.counters = dict(item.split("=") for item in done.stdout.split())
        return analyzer.load(output)


class PilotAndSpectrumTest(MeasurementCase):
    def test_pilot_level_and_frequency(self):
        samples = self.render("--no-rds")
        level, phase, frequency = analyzer.pilot(samples, self.rate, SETTLE)
        report("pilot_level", 100 * level, "% of 75 kHz")
        report("pilot_frequency_error", frequency - 19000, "Hz")
        self.assertAlmostEqual(level, PILOT, delta=0.0002)
        self.assertLess(abs(frequency - 19000), 0.01)
        self.assertLess(min(phase, 2 * math.pi - phase), 0.001)

    def test_nothing_else_in_silence(self):
        body = self.render("--no-rds")[SETTLE:]
        for frequency in (1000, 38000, 57000, 76000):
            self.assertLess(analyzer.level(body, self.rate, frequency), 1e-5, frequency)

    def test_rds_deviation_and_suppressed_carrier(self):
        samples = self.render("--ps", "NEXUS", seconds=1.025)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        rest = [value - PILOT * math.sin(2 * math.pi * 19000 * n / self.rate + phase) for n, value in enumerate(samples)][SETTLE:]
        peak = max(map(abs, rest))
        report("rds_peak_deviation", 75 * peak, "kHz")
        self.assertLessEqual(peak, RDS + 0.0002)
        self.assertGreater(peak, 0.8 * RDS)
        carrier = analyzer.level(rest, self.rate, 57000)
        report("rds_carrier_rest", analyzer.decibels(carrier / RDS), "dB")
        self.assertLess(carrier, 0.02 * RDS)


class StereoTest(MeasurementCase):
    def check_separation(self, frequency):
        for side in ("--left", "--right"):
            samples = self.render(side, frequency, 0.5, "--pre-emphasis", 0)
            _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
            left, right = analyzer.stereo_levels(samples, self.rate, frequency, SETTLE, phase, AUDIO)
            wanted, other = (left, right) if side == "--left" else (right, left)
            separation = analyzer.decibels(wanted / other)
            report(f"separation{side[1:]}_{frequency}_Hz", separation, "dB")
            self.assertAlmostEqual(wanted, 0.5, delta=0.003)
            self.assertGreater(separation, 60)

    def test_separation_at_400_hz(self):
        self.check_separation(400)

    def test_separation_at_1_khz(self):
        self.check_separation(1000)

    def test_separation_at_10_khz(self):
        self.check_separation(10000)

    def test_separation_at_15_khz(self):
        self.check_separation(15000)

    def test_separation_with_the_rds_on_air(self):
        samples = self.render("--left", 1000, 0.5, "--pre-emphasis", 0, "--rt", "Radio text on air")
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        left, right = analyzer.stereo_levels(samples, self.rate, 1000, SETTLE, phase, AUDIO)
        report("separation_with_rds_1000_Hz", analyzer.decibels(left / right), "dB")
        self.assertGreater(analyzer.decibels(left / right), 50)

    def test_the_same_signal_on_both_channels_has_no_side_band(self):
        body = self.render("--left", 1000, 0.5, "--right", 1000, 0.5, "--no-rds", "--pre-emphasis", 0)[SETTLE:]
        self.assertLess(analyzer.level(body, self.rate, 37000), 1e-5)
        self.assertLess(analyzer.level(body, self.rate, 39000), 1e-5)
        self.assertAlmostEqual(analyzer.level(body, self.rate, 1000), 0.5 * (1 - PILOT), delta=0.002)

    def test_opposite_signals_are_two_side_bands_around_a_suppressed_carrier(self):
        body = self.render("--left", 1000, 0.5, "--right", 1000, -0.5, "--no-rds", "--pre-emphasis", 0)[SETTLE:]
        self.assertLess(analyzer.level(body, self.rate, 1000), 1e-5)
        self.assertLess(analyzer.level(body, self.rate, 38000), 1e-5)
        for frequency in (37000, 39000):
            self.assertAlmostEqual(analyzer.level(body, self.rate, frequency), 0.25 * (1 - PILOT), delta=0.002)

    def test_audio_above_the_band_does_not_reach_the_pilot(self):
        body = self.render("--left", 18000, 1, "--right", 18000, 1, "--mono", "--no-rds", "--pre-emphasis", 0)[SETTLE:]
        leak = analyzer.level(body, self.rate, 18000)
        body = self.render("--left", 19000, 1, "--right", 19000, 1, "--mono", "--no-rds", "--pre-emphasis", 0)[SETTLE:]
        stopped = analyzer.level(body, self.rate, 19000)
        report("audio_attenuation_18_kHz", -analyzer.decibels(leak), "dB")
        report("audio_attenuation_19_kHz", -analyzer.decibels(stopped), "dB")
        self.assertLess(analyzer.decibels(stopped), -65)

    def test_pre_emphasis_in_the_composite(self):
        for tau in (50, 75):
            for frequency in (1000, 10000):
                body = self.render("--left", frequency, 0.1, "--right", frequency, 0.1, "--mono", "--no-rds",
                                   "--pre-emphasis", tau)[SETTLE:]
                gain = analyzer.level(body, self.rate, frequency) / 0.1
                expected = math.sqrt(1 + (2 * math.pi * frequency * tau * 1e-6) ** 2)
                self.assertAlmostEqual(analyzer.decibels(gain), analyzer.decibels(expected), delta=0.2)

    def test_full_scale_stays_inside_the_deviation(self):
        samples = self.render("--left", 15000, 1, "--right", 400, 1)
        report("full_scale_peak_before_limit", 100 * float(self.counters["peak"]), "% of 75 kHz")
        report("full_scale_limited_samples", 100 * float(self.counters["audio_limited"]) / len(samples), "% of the samples")
        self.assertGreater(int(self.counters["audio_limited"]), 0)
        self.assertLessEqual(max(map(abs, samples)), 1.0 + 1e-6)
        level, _, _ = analyzer.pilot(samples, self.rate, SETTLE)
        report("full_scale_pilot_level", 100 * level, "% of 75 kHz")
        self.assertAlmostEqual(level, PILOT, delta=0.009)

    def test_pilot_and_rds_are_not_limited(self):
        options = ("--ps", "NEXUS", "--pre-emphasis", 75)
        silent = self.render(*options)
        loud = self.render("--left", 10000, 1, "--right", 10000, 1, "--mono", *options)
        quiet = self.render("--mono", *options)
        # In mono there is no pilot; what is left above the audio share can only be the RDS.
        self.assertLessEqual(max(map(abs, quiet)), RDS + 1e-6)
        self.assertLessEqual(max(map(abs, loud)), 1.0 + 1e-6)
        self.assertLessEqual(max(map(abs, silent)), PILOT + RDS + 1e-6)


class RdsTest(MeasurementCase):
    TEXT = "NEXUSWAVE stage 1: basic RDS from the PC"

    def decode(self, *options, quadrature=True):
        samples = self.render("--pi", "E123", "--pty", 10, "--ps", "NEXUS FM", "--rt", self.TEXT, *options, seconds=2.6)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, quadrature))
        return groups, bad, analyzer.rds_programme(groups)

    def check(self, groups, bad, programme):
        self.assertGreaterEqual(len(groups), 24)
        self.assertEqual(bad, 0)
        self.assertEqual(programme, {"pi": 0xE123, "pty": 10, "tp": False, "stereo": True, "ps": "NEXUS FM",
                                     "radiotext": self.TEXT})

    def test_a_receiver_reads_the_programme(self):
        groups, bad, programme = self.decode()
        report("rds_groups_decoded", len(groups), "groups")
        report("rds_groups_with_errors", bad, "groups")
        self.check(groups, bad, programme)

    def test_it_reads_it_with_audio_on_air(self):
        self.check(*self.decode("--left", 1000, 0.7, "--right", 14000, 0.3))

    def test_in_phase_subcarrier(self):
        self.check(*self.decode("--in-phase", quadrature=False))


class OtherRateTest(MeasurementCase):
    rate = 228000

    def test_pilot_and_separation_at_228_khz(self):
        samples = self.render("--left", 1000, 0.5, "--no-rds", "--pre-emphasis", 0)
        level, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        left, right = analyzer.stereo_levels(samples, self.rate, 1000, SETTLE, phase, 1 - PILOT)
        self.assertAlmostEqual(level, PILOT, delta=0.0002)
        self.assertGreater(analyzer.decibels(left / right), 60)


if __name__ == "__main__":
    unittest.main()
