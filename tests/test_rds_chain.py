"""NEXUSWAVE-AUDIO-DSP - the whole RDS chain on a PC: the settings text that NEXUSWAVE-STUDIO writes, given to the engine as
the order rds.apply, modulated into the composite and read back from its samples by the Python analyser.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import subprocess
import unittest
from pathlib import Path

from test_measurements import SETTLE, MeasurementCase, analyzer

STATION = Path(__file__).resolve().parent / "vectors" / "station.rds"
MINUTE = 29_000_000  # minutes since 1970 of the minute that begins during the signal
TEXT = "Canci\u00f3n del d\u00eda: m\u00fasica=s\u00ed"


class RdsChainTest(MeasurementCase):
    def settings(self, name, text):
        path = Path(self.folder.name) / name
        path.write_bytes(text.encode("utf-8"))
        return path

    def receive(self, *options, seconds):
        samples = self.render(*options, seconds=seconds)
        _, phase, _ = analyzer.pilot(samples, self.rate, SETTLE)
        groups, bad = analyzer.rds_groups(analyzer.rds_bits(samples, self.rate, phase, True))
        self.assertEqual(bad, 0)
        return groups

    def test_what_studio_writes_is_what_a_receiver_reads(self):
        groups = self.receive("--settings", STATION, "--utc", MINUTE * 60 - 2, seconds=4.6)
        programme = analyzer.rds_programme(groups)
        clock = programme.pop("clock")
        self.assertEqual(sorted(programme.pop("frequencies")), [876, 987, 1079])
        self.assertEqual(programme, {"pi": 0xC201, "pty": 10, "tp": True, "stereo": True, "ps": "NEXUS FM",
                                     "radiotext": TEXT})
        self.assertEqual(clock, {"day": 40587 + MINUTE // 1440, "hour": MINUTE // 60 % 24, "minute": MINUTE % 60,
                                 "offset": 2})
        self.assertEqual(analyzer.rds_switches(groups), {"ta": False, "music": True, "di": 1})
        self.assertEqual(analyzer.rds_networks(groups), {0xC202: {
            "tp": True, "ta": False, "pty": 3, "ps": "TRAFICO ", "frequencies": [891, 900], "mapped": [(987, 991)],
            "switches": []}})

    def test_a_change_made_while_on_air_reaches_the_receiver(self):
        later = STATION.read_text(encoding="utf-8").replace("ps=NEXUS FM", "ps=DIRECTO").replace(
            "radiotext=" + TEXT, "radiotext=Otra cosa").replace("eon.ta=0", "eon.ta=1")
        groups = self.receive("--settings", STATION, "--then", 1.5, self.settings("later.rds", later), seconds=4.0)
        announcements = [b for _, b, _, _ in groups if b >> 11 == 29]
        self.assertEqual(len(announcements), 4)
        self.assertEqual(analyzer.rds_networks(groups)[0xC202]["switches"], [True] * 4)
        first = groups.index(next(g for g in groups if g[1] >> 11 == 29))
        after = groups[first:]
        programme = analyzer.rds_programme(after)
        self.assertEqual((programme["ps"], programme["radiotext"]), ("DIRECTO ", "Otra cosa"))
        # A different text flips the A/B flag of the receivers.
        flags = lambda part: {b >> 4 & 1 for _, b, _, _ in part if b >> 11 == 4}
        self.assertEqual(len(flags(groups[:first])), 1)
        self.assertEqual(flags(after), {1 - next(iter(flags(groups[:first])))})

    def test_the_station_groups_are_read_back(self):
        groups = self.receive("--settings", STATION.with_name("station_extras.rds"), seconds=11.0)
        found = analyzer.rds_station(groups)
        plus = found.pop("rtplus")
        self.assertEqual(found, {"ecc": 0xE2, "lic": 0x0A, "ptyn": "Tangos  ", "long_ps": "Radio \u00d1and\u00fa de Yecla"})
        self.assertEqual(plus, {"toggle": 0, "running": 1, "tags": [(1, 7, 6), (4, 17, 13)]})
        programme = analyzer.rds_programme(groups)
        self.assertEqual(programme["ps"], "NEXUS FM")
        self.assertEqual(programme["radiotext"], "Ahora: Volver de Carlos Gardel")

    def test_a_sequence_of_the_station_is_followed(self):
        text = STATION.with_name("station_extras.rds").read_text(encoding="utf-8") + "sequence=0A,0A,10A\n"
        groups = self.receive("--settings", self.settings("sequence.rds", text), seconds=2.6)
        kinds = [b >> 12 for _, b, _, _ in groups]
        self.assertEqual(set(kinds), {0, 10})
        start = kinds.index(10)
        self.assertEqual(kinds[start:start + 6], [10, 0, 0, 10, 0, 0])

    def test_refused_settings_stop_the_tool(self):
        for text in ("nexuswave-rds=1\npi=0001\n", "nexuswave-rds=1\ncolour=red\n"):
            with self.assertRaises(subprocess.CalledProcessError):
                self.render("--settings", self.settings("refused.rds", text))


if __name__ == "__main__":
    unittest.main()
