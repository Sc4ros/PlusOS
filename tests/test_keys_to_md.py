"""Tests de tools/keys_to_md.py (lancer : python -m unittest discover tests)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import keys_to_md  # noqa: E402

SAMPLE = """# PlusOS Hello Math+ 0.1.0 - test clavier
# model=Graph Math+ / fx-CG100
# os=02.00.0000
# api=2
# label;seen;key_hex;key_name;row;col
HOME;1;0x84;HOME;9;5
ON;0;;;;
"""


class KeysToMdTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())

    def test_measured(self):
        src = self.tmp / "KEYS.TXT"
        src.write_text(SAMPLE, encoding="ascii")
        out = self.tmp / "KEYS.md"
        self.assertEqual(keys_to_md.main([str(src), "-o", str(out)]), 0)
        text = out.read_text(encoding="utf-8")
        self.assertIn("02.00.0000", text)
        self.assertIn("| HOME | oui | 0x84 | HOME | 9 | 5 |", text)
        self.assertIn("| ON | **non** |", text)
        self.assertIn("Touches vues : 1 / 2", text)

    def test_invalid_line(self):
        src = self.tmp / "KEYS.TXT"
        src.write_text("HOME;1;0x84\n", encoding="ascii")
        self.assertEqual(keys_to_md.main([str(src), "-o", str(self.tmp / "x.md")]), 1)

    def test_template(self):
        out = self.tmp / "KEYS.md"
        self.assertEqual(keys_to_md.main(["--template", "-o", str(out)]), 0)
        text = out.read_text(encoding="utf-8")
        self.assertIn("NON CONFIRMÉ", text)
        self.assertIn("| BACK | `KEY_BACK` | 0x74 | 22 (déduit) |", text)
        self.assertIn("| OK | `KEY_OK` | 0xac | 24 |", text)


if __name__ == "__main__":
    unittest.main()
