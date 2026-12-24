"""NEXUSWAVE-AUDIO-DSP - automatic measurements of the composite that the C++ generator writes (simulation on a PC).

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

Needs the program render_mpx, built with the host tests into build/tests. Without it the measurements are skipped, except in CI.
"""
import cmath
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
SOURCE_RATES = (44100, 48000, 88200, 96000)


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
        samples = self.render("--pi", "E123", "--ps", "NEXUS", seconds=1.025)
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
        samples = self.render("--left", 1000, 0.5, "--pre-emphasis", 0, "--pi", "E123", "--rt", "Radio text on air")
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
        samples = self.render("--left", 15000, 1, "--right", 400, 1, "--pi", "E123")
        report("full_scale_peak_before_limit", 100 * float(self.counters["peak"]), "% of 75 kHz")
        report("full_scale_limited_samples", 100 * float(self.counters["audio_limited"]) / len(samples), "% of the samples")
        self.assertGreater(int(self.counters["audio_limited"]), 0)
        self.assertLessEqual(max(map(abs, samples)), 1.0 + 1e-6)
        level, _, _ = analyzer.pilot(samples, self.rate, SETTLE)
        report("full_scale_pilot_level", 100 * level, "% of 75 kHz")
        self.assertAlmostEqual(level, PILOT, delta=0.009)

    def test_pilot_and_rds_are_not_limited(self):
        options = ("--pi", "E123", "--ps", "NEXUS", "--pre-emphasis", 75)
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
        samples = self.render("--pi", "E123", "--pty", 10, "--ps", "NEXUS FM", "--rt", self.TEXT, *options, seconds=4.6)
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

    def test_nothing_on_57_khz_without_a_programme_identification(self):
        body = self.render("--ps", "NEXUS FM", "--rt", self.TEXT)[SETTLE:]
        self.assertLess(analyzer.level(body, self.rate, 57000), 1e-5)
        self.assertLessEqual(max(map(abs, body)), PILOT + 1e-6)

    def test_an_identification_that_arrives_late_starts_the_rds_there(self):
        samples = self.render("--pi", "E123", "--pi-at", 1, "--ps", "NEXUS FM", seconds=2.2)
        start = self.rate
        # Silence: before the identification there is only the pilot.
        self.assertLessEqual(max(map(abs, samples[SETTLE:start])), PILOT + 1e-6)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        self.assertEqual(bad, 0)
        self.assertGreaterEqual(len(groups), 10)
        self.assertEqual(analyzer.rds_programme(groups)["ps"], "NEXUS FM")


class RdsFrequenciesAndClockTest(MeasurementCase):
    def test_frequencies_and_clock_time_are_read_back(self):
        samples = self.render("--pi", "E123", "--ps", "NEXUS", "--af", "876,995,1079", "--utc", (98765 - 40587) * 86400 + 23 * 3600 + 58 * 60 + 59,
                              "--clock-offset", -5, seconds=1.6)
        pilot_phase = analyzer.pilot(samples, self.rate, SETTLE)[1]
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, pilot_phase))
        self.assertEqual(bad, 0)
        found = analyzer.rds_programme(groups)
        self.assertEqual(sorted(found["frequencies"]), [876, 995, 1079])
        self.assertEqual(found["clock"], {"day": 98765, "hour": 23, "minute": 59, "offset": -5})


class RdsCharacterTest(MeasurementCase):
    def decode(self, name, text):
        samples = self.render("--pi", "E123", "--ps-hex", name.encode("utf-8").hex(), "--rt-hex", text.encode("utf-8").hex(),
                              seconds=6.0)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        self.assertEqual(bad, 0)
        return analyzer.rds_programme(groups)

    def test_accented_texts_read_back(self):
        programme = self.decode("Se\u00f1al \u00d1", "\u00bfQu\u00e9 tal? A\u00f1o, canci\u00f3n, \u00fcber, fa\u00e7ade: 5 \u20ac y 3 $")
        self.assertEqual(programme["ps"], "Se\u00f1al \u00d1 ")
        self.assertEqual(programme["radiotext"], "\u00bfQu\u00e9 tal? A\u00f1o, canci\u00f3n, \u00fcber, fa\u00e7ade: 5 \u20ac y 3 $")

    def test_every_character_of_the_table_reads_back(self):
        table = analyzer.G0.replace("\ufffd", "")
        self.assertEqual(len(table), 222)
        self.assertEqual(len(set(table)), 222)
        for start in range(0, len(table), 64):
            text = table[start:start + 64]
            programme = self.decode(text[:8], text)
            # The text and the name go through different groups.
            self.assertEqual(programme["ps"], text[:8].ljust(8))
            self.assertEqual(programme["radiotext"], text)
        report("rds_characters_read_back", len(table), "characters")

    def test_a_character_outside_the_table_is_refused(self):
        with self.assertRaises(subprocess.CalledProcessError) as refused:
            self.render("--ps-hex", "a^b".encode("utf-8").hex())
        self.assertIn("character 2 (U+005E) is not in the RDS character table", refused.exception.stderr)


class LimiterTest(MeasurementCase):
    """The peak limiter of the audio part, on synthetic signals: the pilot, the 38 kHz and the 57 kHz must keep their level."""

    LOUD = ("--left", 15000, 1, "--right", 400, -1, "--limiter", "on")

    def test_loud_audio_stays_inside_the_deviation_without_clipping(self):
        samples = self.render(*self.LOUD, "--pi", "E123")
        report("limiter_peak_before_limit", 100 * float(self.counters["peak"]), "% of 75 kHz")
        report("limiter_lowest_gain", float(self.counters["limiter_lowest_gain"]), "of 1")
        report("limiter_reduced_samples", 100 * float(self.counters["limiter_reduced"]) / len(samples), "% of the samples")
        self.assertLessEqual(max(map(abs, samples)), 1.0 + 1e-6)
        self.assertGreater(float(self.counters["peak"]), 1.0)
        self.assertGreater(int(self.counters["limiter_reduced"]), 0)
        self.assertEqual(int(self.counters["limiter_clipped"]), 0)
        self.assertEqual(int(self.counters["audio_limited"]), 0)

    def test_pilot_keeps_its_level_under_loud_audio(self):
        samples = self.render(*self.LOUD, "--pi", "E123")
        level, _, frequency = analyzer.pilot(samples, self.rate, SETTLE)
        report("limiter_loud_pilot_level", 100 * level, "% of 75 kHz")
        report("limiter_loud_pilot_frequency_error", frequency - 19000, "Hz")
        self.assertAlmostEqual(level, PILOT, delta=0.002)
        self.assertLess(abs(frequency - 19000), 0.01)

    def test_rds_is_read_back_under_loud_audio(self):
        samples = self.render(*self.LOUD, "--pi", "E123", "--pty", 10, "--ps", "NEXUS FM", "--rt", RdsTest.TEXT, seconds=2.6)
        self.assertLessEqual(max(map(abs, samples)), 1.0 + 1e-6)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        report("limiter_loud_rds_groups_decoded", len(groups), "groups")
        report("limiter_loud_rds_groups_with_errors", bad, "groups")
        self.assertGreaterEqual(len(groups), 24)
        self.assertEqual(bad, 0)
        self.assertEqual(analyzer.rds_programme(groups)["ps"], "NEXUS FM")

    def test_quiet_audio_is_not_touched(self):
        for side in ("--left", "--right"):
            samples = self.render(side, 1000, 0.5, "--pre-emphasis", 0, "--limiter", "on", "--pi", "E123")
            _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
            left, right = analyzer.stereo_levels(samples, self.rate, 1000, SETTLE, phase, AUDIO)
            wanted, other = (left, right) if side == "--left" else (right, left)
            separation = analyzer.decibels(wanted / other)
            report(f"limiter_quiet_separation{side[1:]}_1000_Hz", separation, "dB")
            self.assertAlmostEqual(wanted, 0.5, delta=0.003)
            self.assertGreater(separation, 60)
            self.assertEqual(int(self.counters["limiter_reduced"]), 0)

    def test_quiet_audio_is_the_same_signal_delayed(self):
        options = ("--left", 1000, 0.3, "--right", 5000, 0.2, "--pi", "E123", "--ps", "NEXUS FM")
        plain = self.render(*options, seconds=0.3)
        delay_off = int(self.counters["delay"])
        limited = self.render(*options, "--limiter", "on", seconds=0.3)
        delay = int(self.counters["delay"]) - delay_off
        self.assertEqual(delay, 192)
        self.assertEqual(limited[delay:], plain[:len(plain) - delay])

    def test_a_steady_loud_tone_gets_no_new_products(self):
        # The gain of a steady tone settles at a constant: nothing should appear on 19, 38 or 57 kHz.
        options = ("--left", 15000, 1, "--right", 15000, 1, "--mono", "--no-rds")
        limited = self.render(*options, "--limiter", "on")[SETTLE:]
        tone = analyzer.level(limited, self.rate, 15000)
        worst = -200.0
        for frequency in (19000, 30000, 38000, 45000, 57000):
            worst = max(worst, analyzer.decibels(analyzer.level(limited, self.rate, frequency) / tone))
        report("limiter_steady_tone_strongest_product", worst, "dB")
        self.assertLess(worst, -60)
        self.assertLessEqual(max(map(abs, limited)), 1.0 + 1e-6)

    def test_the_ceiling_setting_lowers_the_audio_peak(self):
        samples = self.render("--left", 1000, 1, "--right", 1000, 1, "--mono", "--no-rds", "--pre-emphasis", 0,
                              "--limiter", "on", "--limiter-ceiling", 0.5)[SETTLE:]
        peak = max(map(abs, samples))
        report("limiter_ceiling_half_audio_peak", 100 * peak, "% of 75 kHz")
        self.assertLessEqual(peak, 0.5 + 1e-6)


class ModulationTest(MeasurementCase):
    """Treble limiter, composite clipper and multiplex power, on made-up tones."""

    def test_the_treble_limiter_in_place_of_the_clipping(self):
        options = ("--left", 15000, 1, "--right", 400, 1, "--pi", "E123", "--limiter", "on")
        self.render(*options)
        before = int(self.counters["audio_clipped"])
        samples = self.render(*options, "--set", "hf_limiter", "on")
        report("hf_limiter_full_scale_clipped_without", 100 * before / (2 * len(samples)), "% of the samples")
        report("hf_limiter_full_scale_clipped_with", int(self.counters["audio_clipped"]), "samples")
        self.assertGreater(before, 0)
        self.assertEqual(int(self.counters["audio_clipped"]), 0)
        self.assertEqual(int(self.counters["audio_limited"]), 0)
        level, _, _ = analyzer.pilot(samples, self.rate, SETTLE)
        self.assertAlmostEqual(level, PILOT, delta=0.002)

    def test_distortion_of_two_tones_with_the_treble_limiter(self):
        # 400 Hz and 10 kHz on both channels: together they pass full scale only after the pre-emphasis.
        def products(switch):
            body = self.render("--left", 400, 0.55, "--right", 400, 0.55, "--add", 10000, 0.45, "--mono", "--no-rds",
                               "--set", "hf_limiter", switch, seconds=0.425)[SETTLE:]
            tone = analyzer.level(body, self.rate, 10000)
            worst = max(analyzer.level(body, self.rate, hz) for hz in (9200, 10800, 8400, 11600))
            return analyzer.decibels(worst / tone)

        clipped = products("off")
        limited = products("on")
        report("two_tone_products_clipping", clipped, "dB")
        report("two_tone_products_treble_limiter", limited, "dB")
        self.assertLess(limited, clipped - 20)

    def rms(self, samples):
        body = samples[SETTLE:]
        return math.sqrt(sum(value * value for value in body) / len(body))

    def test_the_composite_clipper_adds_level_and_spares_pilot_and_rds(self):
        options = ("--left", 997, 0.6, "--right", 4513, 0.6, "--pre-emphasis", 50, "--pi", "E123", "--ps", "NEXUS FM",
                   "--limiter", "on", "--set", "hf_limiter", "on")
        plain = self.render(*options, "--set", "composite_clipper", "off", seconds=2.6)
        plain_peak, plain_rms = max(map(abs, plain)), self.rms(plain)
        samples = self.render(*options, "--set", "composite_clipper", "on", "--set", "clipper_drive_db", 3, seconds=2.6)
        self.assertGreater(int(self.counters["clipper_clipped"]), 0)
        self.assertLessEqual(max(map(abs, samples)), 1.0 + 1e-6)
        self.assertLessEqual(plain_peak, 1.0 + 1e-6)
        gain = analyzer.decibels(self.rms(samples) / plain_rms)
        report("composite_clipper_rms_gain_at_3_dB_drive", gain, "dB")
        self.assertGreater(gain, 0.5)
        level, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        report("composite_clipper_pilot_level", 100 * level, "% of 75 kHz")
        self.assertAlmostEqual(level, PILOT, delta=0.001)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        report("composite_clipper_rds_groups", len(groups), "groups")
        report("composite_clipper_rds_groups_with_errors", bad, "groups")
        self.assertGreaterEqual(len(groups), 24)
        self.assertEqual(bad, 0)

    def test_the_multiplex_power_limiter(self):
        options = ("--left", 997, 0.9, "--right", 997, 0.9, "--pre-emphasis", 0, "--pi", "E123")
        self.render(*options, seconds=3.0)
        free = float(self.counters["power_dbr"])
        self.render(*options, "--set", "power_limit", "on", seconds=20.0)
        held = float(self.counters["power_dbr"])
        report("multiplex_power_free", free, "dBr")
        report("multiplex_power_limited", held, "dBr")
        self.assertGreater(free, 5)
        self.assertLessEqual(held, 0.0)
        self.assertGreater(held, -0.5)


class ConfigFileTest(MeasurementCase):
    """The settings come from the file of the project, not from the code."""

    CONFIG = ROOT / "config" / "mpx.conf"

    def test_the_file_of_the_project_is_the_default(self):
        options = ("--left", 15000, 1, "--right", 400, -1, "--pi", "E123", "--seconds", 0.2)
        plain = self.render(*options)
        configured = self.render("--config", self.CONFIG, *options)
        self.assertEqual(plain, configured)
        self.assertEqual(int(self.counters["limiter_reduced"]), 0)

    def test_a_file_turns_the_limiter_on(self):
        options = ("--left", 15000, 1, "--right", 400, -1, "--pi", "E123", "--seconds", 0.2)
        by_option = self.render("--limiter", "on", "--limiter-attack", 2, *options)
        path = Path(self.folder.name) / "loud.conf"
        path.write_text("# test\nlimiter = on\nlimiter_attack_ms = 2.0   # comment\n", encoding="utf-8")
        by_file = self.render("--config", path, *options)
        self.assertEqual(by_option, by_file)
        self.assertGreater(int(self.counters["limiter_reduced"]), 0)

    def test_a_bad_file_is_refused(self):
        path = Path(self.folder.name) / "bad.conf"
        for text in ("limiter = maybe\n", "limiter_speed = 3\n", "limiter\n", "limiter_release_ms = 1\n"):
            path.write_text(text, encoding="utf-8")
            with self.assertRaises(subprocess.CalledProcessError, msg=text):
                self.render("--config", path)

    def test_the_file_documents_every_setting_of_the_limiter(self):
        text = self.CONFIG.read_text(encoding="utf-8")
        for key in ("limiter", "limiter_ceiling", "limiter_attack_ms", "limiter_release_ms"):
            self.assertRegex(text, rf"(?m)^{key} = ", key)


class OtherRateTest(MeasurementCase):
    rate = 228000

    def test_pilot_and_separation_at_228_khz(self):
        samples = self.render("--left", 1000, 0.5, "--no-rds", "--pre-emphasis", 0)
        level, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        left, right = analyzer.stereo_levels(samples, self.rate, 1000, SETTLE, phase, 1 - PILOT)
        self.assertAlmostEqual(level, PILOT, delta=0.0002)
        self.assertGreater(analyzer.decibels(left / right), 60)


def without_tones(samples, rate, frequencies):
    """What is left of a signal after taking out the given tones: everything that should not be there. Use whole cycles."""
    rest = list(samples)
    for frequency in frequencies:
        value = analyzer.tone(samples, rate, frequency)
        amplitude, phase, step = abs(value), cmath.phase(value), 2 * math.pi * frequency / rate
        rest = [sample - amplitude * math.sin(step * n + phase) for n, sample in enumerate(rest)]
    return rest


def rms(samples) -> float:
    return math.sqrt(sum(value * value for value in samples) / len(samples))


class ConverterTest(MeasurementCase):
    """The sample rate conversion on its own: what leaves the converter, before the MPX chain."""

    def converted(self, source_rate, frequency):
        return self.render("--converted", "--source-rate", source_rate, "--left", frequency, 0.5)[SETTLE:]

    def test_response_in_the_audio_band(self):
        for source_rate in SOURCE_RATES:
            gains = [analyzer.decibels(analyzer.level(self.converted(source_rate, f), self.rate, f) / 0.5)
                     for f in (40, 400, 1000, 5000, 10000, 14000, 15000)]
            report(f"converter_{source_rate}_worst_response_up_to_15_kHz", max(map(abs, gains)), "dB")
            self.assertLess(max(map(abs, gains)), 0.002)

    def test_ultrasonic_content_of_a_high_rate_source_is_stopped(self):
        for source_rate in (88200, 96000):
            worst = -200.0
            for frequency in (25000, 30000, 40000):
                body = self.converted(source_rate, frequency)
                worst = max(worst, analyzer.decibels(rms(body) * math.sqrt(2) / 0.5))
            report(f"converter_{source_rate}_ultrasonic_leak", worst, "dB")
            self.assertLess(worst, -95)

    def test_images_of_a_tone(self):
        for source_rate in SOURCE_RATES:
            worst = -200.0
            for frequency in (1000, 15000):
                body = self.converted(source_rate, frequency)
                images = [k * source_rate + side * frequency for k in (1, 2) for side in (-1, 1)]
                for image in (value for value in images if value < self.rate / 2):
                    worst = max(worst, analyzer.decibels(analyzer.level(body, self.rate, image) / 0.5))
            report(f"converter_{source_rate}_strongest_image", worst, "dB")
            self.assertLess(worst, -95)

    def test_everything_else_over_the_whole_band(self):
        for source_rate in SOURCE_RATES:
            body = self.converted(source_rate, 15000)
            rest = analyzer.decibels(rms(without_tones(body, self.rate, [15000])) / rms(body))
            report(f"converter_{source_rate}_images_and_noise_total_15_kHz", rest, "dB")
            self.assertLess(rest, -90)


class ConvertedSourceTest(MeasurementCase):
    """The composite made from a source that has to be converted."""

    def test_separation_pilot_and_level(self):
        for source_rate in SOURCE_RATES:
            for frequency in (400, 1000, 10000, 15000):
                samples = self.render("--source-rate", source_rate, "--left", frequency, 0.5, "--pre-emphasis", 0)
                level, phase, pilot_frequency = analyzer.pilot(samples, self.rate, SETTLE)
                left, right = analyzer.stereo_levels(samples, self.rate, frequency, SETTLE, phase, AUDIO)
                separation = analyzer.decibels(left / right)
                report(f"separation_from_{source_rate}_at_{frequency}_Hz", separation, "dB")
                self.assertGreater(separation, 60)
                self.assertAlmostEqual(left, 0.5, delta=0.003)
                self.assertAlmostEqual(level, PILOT, delta=0.0002)
                self.assertLess(abs(pilot_frequency - 19000), 0.01)

    def test_same_level_as_a_source_at_the_composite_rate(self):
        for frequency in (1000, 15000):
            options = ("--left", frequency, 0.3, "--right", frequency, 0.3, "--mono", "--no-rds", "--pre-emphasis", 0)
            direct = analyzer.level(self.render(*options)[SETTLE:], self.rate, frequency)
            for source_rate in SOURCE_RATES:
                body = self.render("--source-rate", source_rate, *options)[SETTLE:]
                difference = analyzer.decibels(analyzer.level(body, self.rate, frequency) / direct)
                report(f"response_from_{source_rate}_against_direct_at_{frequency}_Hz", difference, "dB")
                self.assertLess(abs(difference), 0.002)

    def test_nothing_else_in_the_composite(self):
        for source_rate in SOURCE_RATES:
            body = self.render("--source-rate", source_rate, "--left", 15000, 0.5, "--right", 15000, 0.5, "--mono",
                               "--no-rds", "--pre-emphasis", 0)[SETTLE:]
            rest = analyzer.decibels(rms(without_tones(body, self.rate, [15000])) / rms(body))
            report(f"composite_from_{source_rate}_rest_total", rest, "dB")
            self.assertLess(rest, -80)

    def test_tones_above_the_band_leave_the_pilot_alone(self):
        for source_rate in SOURCE_RATES:
            worst = 0.0
            for frequency in (18000, 19000, 20000, 22000):
                samples = self.render("--source-rate", source_rate, "--left", frequency, 0.5, "--right", frequency, 0.5,
                                      "--pre-emphasis", 0, "--no-rds")
                level, _, _ = analyzer.pilot(samples, self.rate, SETTLE)
                worst = max(worst, abs(level - PILOT))
            report(f"pilot_change_with_high_tones_from_{source_rate}", 100 * worst, "% of 75 kHz")
            self.assertLess(worst, 0.0002)

    def test_default_pre_emphasis_and_rds_with_a_44_1_khz_source(self):
        body = self.render("--source-rate", 44100, "--left", 10000, 0.1, "--right", 10000, 0.1, "--mono", "--no-rds")[SETTLE:]
        gain = analyzer.level(body, self.rate, 10000) / 0.1
        expected = math.sqrt(1 + (2 * math.pi * 10000 * 50e-6) ** 2)
        self.assertAlmostEqual(analyzer.decibels(gain), analyzer.decibels(expected), delta=0.2)
        samples = self.render("--source-rate", 44100, "--left", 1000, 0.7, "--pi", "E123", "--ps", "NEXUS FM", seconds=1.3)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        self.assertEqual(bad, 0)
        self.assertEqual(analyzer.rds_programme(groups)["ps"], "NEXUS FM")


if __name__ == "__main__":
    unittest.main()
