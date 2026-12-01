"""Tests de PlusOS Lite (Python officiel de la Graph Math+) avec le faux
module casioplot de python/emu."""
import importlib
import re
import runpy
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LITE = ROOT / "python" / "lite"
EMU = ROOT / "python" / "emu"
for p in (str(EMU), str(LITE)):
    if p not in sys.path:
        sys.path.insert(0, p)

import casioplot  # noqa: E402  (faux module)

UP, DOWN, LEFT, RIGHT, OK, EXE, BACK = 14, 34, 23, 25, 24, 95, 22


def scripts():
    return sorted(LITE.glob("*.py"))


class CalculatorLimitsTest(unittest.TestCase):
    """Limites du manuel Casio (docs/RESEARCH.md)."""

    def test_limits(self):
        for p in scripts():
            raw = p.read_bytes()
            text = raw.decode("ascii")                       # ASCII seulement
            lines = text.replace("\r\n", "\n").split("\n")
            self.assertLessEqual(len(lines), 300, p.name)   # 300 lignes
            for i, line in enumerate(lines, 1):
                self.assertLessEqual(len(line), 255, f"{p.name}:{i}")
                self.assertNotIn("\t", line, f"{p.name}:{i}")
            self.assertLessEqual(len(p.stem), 8, p.name)    # nom court
            # MicroPython 1.9.4 : pas de f-string ni d'opérateur « := ».
            self.assertIsNone(re.search(r"(?<![\w'\"])[fF]['\"]", text), p.name)
            self.assertNotIn(":=", text, p.name)
            compile(text, str(p), "exec")

    def test_courses_up_to_date(self):
        spec = importlib.util.spec_from_file_location("pmd2lite", ROOT / "tools" / "pmd2lite.py")
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        current = (LITE / "lfiches.py").read_bytes().replace(b"\r\n", b"\n").decode("ascii")
        self.assertEqual(current, mod.generate())


class LogicTest(unittest.TestCase):
    def setUp(self):
        casioplot.reset()

    def test_2048(self):
        import l2048
        self.assertEqual(l2048.g_slide_line([2, 2, 2, 2]), ([4, 4, 0, 0], 8))
        self.assertEqual(l2048.g_slide_line([2, 0, 2, 4]), ([4, 4, 0, 0], 4))
        g = [[0, 0, 0, 2], [0] * 4, [0] * 4, [2, 0, 0, 0]]
        n, pts, moved = l2048.g_move(g, 0)
        self.assertTrue(moved)
        self.assertEqual(n[0], [2, 0, 0, 0])
        self.assertFalse(l2048.g_move(n, 0)[2])
        full = [[2, 4, 2, 4], [4, 2, 4, 2], [2, 4, 2, 4], [4, 2, 4, 2]]
        self.assertFalse(l2048.g_can_move(full))

    def test_morpion_cpu_never_loses_without_mistakes(self):
        import lmorp
        wins = 0

        def explore(b):
            nonlocal wins
            for i in range(9):
                if b[i]:
                    continue
                b[i] = 1
                w = lmorp.m_winner(b)
                if w == 1:
                    wins += 1
                elif not w:
                    m = lmorp.m_best(b, 2)[1]
                    b[m] = 2
                    if not lmorp.m_winner(b):
                        explore(b)
                    b[m] = 0
                b[i] = 0
        explore([0] * 9)
        self.assertEqual(wins, 0)

    def test_mines_flood(self):
        import lmines
        opened = set()
        lmines.d_open({(15, 8)}, opened, 0, 0)
        self.assertEqual(len(opened), lmines.D_W * lmines.D_H - 1)
        self.assertEqual(lmines.d_near({(1, 1)}, 0, 0), 1)

    def test_snake_step(self):
        import lsnake
        body = [(5, 5), (4, 5), (3, 5)]
        nb, eat, dead = lsnake.sn_step(body, (1, 0), (6, 5))
        self.assertTrue(eat)
        self.assertEqual(len(nb), 4)
        self.assertTrue(lsnake.sn_step([(0, 0)], (-1, 0), None)[2])     # mur
        loop = [(5, 5), (5, 6), (4, 6), (4, 5), (3, 5)]
        self.assertTrue(lsnake.sn_step(loop, (-1, 0), None)[2])         # se mord


class RunTest(unittest.TestCase):
    """Parties entières dans le faux casioplot : aucune erreur, des images."""

    def setUp(self):
        casioplot.reset()

    def play(self, fn, keys):
        casioplot.press(*keys)
        try:
            return fn()
        except casioplot.Stop:
            return None

    def test_games_run(self):
        import l2048
        import lenvol
        import lmines
        import lmorp
        import lsnake
        self.play(lsnake.snake, [UP, RIGHT, DOWN])                 # finit dans un mur
        self.assertGreater(casioplot.frames, 5)
        self.play(l2048.jeu2048, [LEFT, UP, RIGHT, DOWN] * 5 + [BACK])
        self.play(lmorp.morpion, [OK, RIGHT, OK, DOWN, OK, LEFT, OK, BACK])
        self.play(lmines.demineur, [OK, RIGHT, EXE, DOWN, OK, BACK])
        self.play(lenvol.envol, [OK] + [0] * 30 + [OK] + [BACK])

    def test_menu_secret_code_and_fiches(self):
        # Accueil : code 1 7 2 9 -> menu secret -> test clavier -> retour ;
        # puis OK -> menu -> Fiches -> première fiche -> défilement -> retour.
        keys = [81, 61, 82, 63,             # 1 7 2 9
                OK, 42, BACK, BACK,         # test du clavier
                BACK,                       # quitte le menu secret
                OK, UP, OK,                 # menu principal -> Fiches (dernier)
                OK, DOWN, RIGHT, LEFT, BACK, BACK, BACK, BACK]
        casioplot.press(*keys)
        try:
            runpy.run_path(str(LITE / "plusos.py"), run_name="__main__")
        except casioplot.Stop:
            self.fail("le menu attend encore des touches")
        texts = " ".join(t[2] for t in casioplot.shown)
        self.assertIn("PlusOS Lite", texts)


if __name__ == "__main__":
    unittest.main()
