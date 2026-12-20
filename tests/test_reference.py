"""NEXUSWAVE-AUDIO-DSP - the reference model.

Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
"""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "reference"))
from mpx_reference import mpx_sample, rds_checkword


class ReferenceTest(unittest.TestCase):
    def test_same_values_as_the_core_tests(self):
        self.assertAlmostEqual(mpx_sample(1, 1, 0), 0.9)
        self.assertEqual(rds_checkword(1, 0), 0x1B9)
        self.assertEqual(rds_checkword(0, 0x0FC), 0x0FC)


if __name__ == "__main__":
    unittest.main()
