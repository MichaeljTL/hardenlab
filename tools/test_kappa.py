"""Pruebas de tools/kappa.py (hallazgo H3 de #20). Uso: python3 -m unittest tools/test_kappa.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kappa import cohen_kappa  # noqa: E402


class CohenKappaTest(unittest.TestCase):
    def test_acuerdo_total_da_uno(self) -> None:
        self.assertEqual(cohen_kappa(["0", "1", "2", "na"], ["0", "1", "2", "na"]), 1.0)

    def test_caso_calculado_a_mano(self) -> None:
        # po = 0.75; pe = (2*1 + 2*3) / 16 = 0.5 -> κ = (0.75 - 0.5) / 0.5 = 0.5
        self.assertAlmostEqual(cohen_kappa(["0", "0", "1", "1"], ["0", "1", "1", "1"]), 0.5)

    def test_largos_distintos_falla(self) -> None:
        with self.assertRaises(ValueError):
            cohen_kappa(["0"], ["0", "1"])


if __name__ == "__main__":
    unittest.main()
