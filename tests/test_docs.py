"""NEXUSWAVE-AUDIO-DSP - the documented settings are the ones of the configuration file.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class DocumentationTest(unittest.TestCase):
    def test_every_setting_with_its_default(self):
        config = (ROOT / "config" / "mpx.conf").read_text(encoding="utf-8")
        document = (ROOT / "docs" / "CONFIGURATION.md").read_text(encoding="utf-8")
        settings = re.findall(r"^([a-z_]+) = (\S+)$", config, re.MULTILINE)
        self.assertTrue(settings)
        for name, value in settings:
            with self.subTest(name):
                self.assertIn(f"| `{name}` | {value} |", document)


if __name__ == "__main__":
    unittest.main()
