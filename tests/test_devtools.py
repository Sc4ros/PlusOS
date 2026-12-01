"""Tests des outils de développement : new_game, size_report, md2pmd."""
import importlib.util
import shutil
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "tools" / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class NewGameTest(unittest.TestCase):
    def test_creates_and_registers(self):
        new_game = load("new_game")
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            for rel in ("games/game.h", "launcher/CMakeLists.txt", "launcher/src/catalog.c"):
                (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
                shutil.copy(ROOT / rel, tmp / rel)
            self.assertEqual(new_game.main(["course", "Course folle", "Crazy race", "--root", str(tmp)]), 0)
            code = (tmp / "games/course/course.c").read_text(encoding="utf-8")
            self.assertIn("plus_game_t const game_course", code)
            self.assertIn('.save_id = "COURSE"', code)
            self.assertIn("extern plus_game_t const game_course;",
                          (tmp / "games/game.h").read_text(encoding="utf-8"))
            self.assertIn("${GAMES_DIR}/course/course.c",
                          (tmp / "launcher/CMakeLists.txt").read_text(encoding="utf-8"))
            cat = (tmp / "launcher/src/catalog.c").read_text(encoding="utf-8")
            self.assertIn("open_course", cat)
            self.assertIn('"Course folle", "Crazy race"', cat)
            # Une deuxième fois : refusé, rien n'est dupliqué.
            self.assertEqual(new_game.main(["course", "X", "--root", str(tmp)]), 1)
            self.assertEqual(cat.count("open_course(void)"), 1)
            # Identifiant invalide
            self.assertEqual(new_game.main(["Mauvais-Nom", "X", "--root", str(tmp)]), 2)


class SizeReportTest(unittest.TestCase):
    def test_budget(self):
        size_report = load("size_report")
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            (tmp / "PlusOS_cw.g3a").write_bytes(b"x" * 2000)
            (tmp / "Hello_cw.g3a").write_bytes(b"x" * 500)
            self.assertEqual(size_report.main(["--dist", str(tmp), "--budget", "3000"]), 0)
            self.assertEqual(size_report.main(["--dist", str(tmp), "--budget", "1000"]), 1)


class Md2PmdTest(unittest.TestCase):
    def test_convert(self):
        md2pmd = load("md2pmd")
        warnings = []
        md = ("# Titre\n\nUn *paragraphe* sur\ndeux lignes avec `code` et un [lien](http://x).\n\n"
              "### Sous-partie\n1. premier\n2. **deuxième**\n\n> à retenir\n\n"
              "$$\nx^{2}\n$$\n\n| a | b |\n")
        out = md2pmd.convert(md, "maths", 3, warn=warnings.append)
        lines = out.splitlines()
        self.assertEqual(lines[0], "@ordre: 3")
        self.assertIn("# Titre", lines)
        self.assertIn("Un paragraphe sur deux lignes avec code et un lien.", lines)
        self.assertIn("## Sous-partie", lines)
        self.assertIn("- **deuxième**", lines)
        self.assertIn("> à retenir", lines)
        self.assertIn("$$x^{2}$$", lines)
        self.assertTrue(any("tableau" in w for w in warnings))


if __name__ == "__main__":
    unittest.main()
