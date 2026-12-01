"""Tests du site PlusOS (vitrine + Studio)."""
import importlib.util
import io
import json
import shutil
import subprocess
import tempfile
import unittest
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NODE = shutil.which("node")


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "tools" / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class BuildSiteTest(unittest.TestCase):
    def test_catalog(self):
        build_site = load("build_site")
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            dist = tmp / "dist"
            dist.mkdir()
            (dist / "PlusOS_cw.g3a").write_bytes(b"G3A" * 100)
            out = tmp / "site"
            self.assertEqual(build_site.main(["--dist", str(dist), "--out", str(out)]), 0)
            data = json.loads((out / "data/catalog.json").read_text(encoding="utf-8"))
            ids = [g["id"] for g in data["games"]]
            self.assertEqual(ids[:3], ["dedale", "cubes", "sauts"])     # ordre du lanceur
            self.assertEqual(len(ids), len(list((ROOT / "games").glob("*/game.json"))))
            for g in data["games"]:
                self.assertTrue(g["help"]["fr"], g["id"])
                self.assertTrue(g["image"] and (out / g["image"]).exists(), g["id"])
            self.assertEqual(data["g3a"]["size"], 300)
            self.assertTrue((out / "files/PlusOS_cw.g3a").exists())
            self.assertIn("plusos.py", [f["name"] for f in data["lite"]])
            for f in data["lite"]:
                self.assertIn(b"\r\n", (out / f["file"]).read_bytes())
            self.assertTrue((out / "data/catalog.js").read_text(encoding="utf-8")
                            .startswith("window.PLUSOS_CATALOG = "))
            for page in ("index.html", "install.html", "studio.html"):
                html = (out / page).read_text(encoding="utf-8")
                self.assertIn('lang="fr"', html)
                self.assertNotIn("http://", html)                       # pas de ressource externe
                self.assertNotIn("<script src=\"http", html)

    def test_no_g3a(self):
        build_site = load("build_site")
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            self.assertEqual(build_site.main(["--dist", str(tmp / "vide"), "--out", str(tmp / "s")]), 0)
            data = json.loads((tmp / "s/data/catalog.json").read_text(encoding="utf-8"))
            self.assertIsNone(data["g3a"])


@unittest.skipUnless(NODE, "node absent")
class StudioJsTest(unittest.TestCase):
    def node(self, script: str) -> bytes:
        r = subprocess.run([NODE, "-e", script], cwd=ROOT / "studio/js", capture_output=True)
        self.assertEqual(r.returncode, 0, r.stderr.decode())
        return r.stdout

    def test_zip(self):
        out = self.node(
            "const z=require('./zip.js');"
            "const bin=new Uint8Array(70000);for(let i=0;i<bin.length;i++)bin[i]=(i*7)&255;"
            "const zip=z.makeZip([{name:'PLUSOS.CFG',data:'hide = SNAKE\\r\\n'},"
            "{name:'lite/é.py',data:'print(1)'},{name:'a.g3a',data:bin}],new Date(2026,11,1,12,30));"
            "process.stdout.write(Buffer.from(zip));")
        with zipfile.ZipFile(io.BytesIO(out)) as zf:
            self.assertIsNone(zf.testzip())                          # CRC justes
            self.assertEqual(zf.namelist(), ["PLUSOS.CFG", "lite/é.py", "a.g3a"])
            self.assertEqual(zf.read("PLUSOS.CFG"), b"hide = SNAKE\r\n")
            data = zf.read("a.g3a")
            self.assertEqual(len(data), 70000)
            self.assertEqual(data[:3], bytes([0, 7, 14]))
            self.assertEqual(zf.getinfo("a.g3a").date_time, (2026, 12, 1, 12, 30, 0))

    def test_cfg(self):
        out = self.node(
            "const c=require('./config.js');"
            "const r=[c.checkSecret(''),c.checkSecret('7 7 up down'),c.checkSecret('UP DOWN'),"
            "c.checkSecret('UP HOME DOWN LEFT'),c.checkSecret('UP BOOM DOWN LEFT')];"
            "process.stdout.write(JSON.stringify({r:r,cfg:c.makeCfg(['SNAKE','G2048'],['7','7','UP','DOWN'])}));")
        d = json.loads(out)
        ok = [x["ok"] for x in d["r"]]
        self.assertEqual(ok, [True, True, False, False, False])
        self.assertEqual(d["r"][1]["keys"], ["7", "7", "UP", "DOWN"])
        cfg = d["cfg"]
        self.assertIn("\r\nsecret = 7 7 UP DOWN\r\n", cfg)
        self.assertIn("\r\nhide = SNAKE G2048\r\n", cfg)
        cfg.encode("ascii")                                            # lisible partout


if __name__ == "__main__":
    unittest.main()
