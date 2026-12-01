"""Le fichier des cours compilé dans PlusOS doit correspondre aux fiches."""
import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def load_pmd2c():
    spec = importlib.util.spec_from_file_location("pmd2c", ROOT / "tools" / "pmd2c.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Pmd2cTest(unittest.TestCase):
    def test_courses_data_up_to_date(self):
        pmd2c = load_pmd2c()
        current = pmd2c.OUT.read_text(encoding="utf-8")
        self.assertEqual(current, pmd2c.generate(),
                         "courses_data.c n'est pas à jour : lancer python tools/pmd2c.py")

    def test_every_course_has_title_and_section(self):
        for p in (ROOT / "content" / "cours").glob("*.pmd"):
            text = p.read_text(encoding="utf-8")
            self.assertIn("\n# ", "\n" + text, p.name)
            self.assertIn("\n## ", text, p.name)

    def test_c_string_escapes(self):
        pmd2c = load_pmd2c()
        self.assertEqual(pmd2c.c_string('a "b" \\frac'), '        "a \\"b\\" \\\\frac\\n"')


if __name__ == "__main__":
    unittest.main()
