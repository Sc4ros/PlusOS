#!/usr/bin/env python3
"""Assemble le site statique de PlusOS (vitrine + Studio) dans un dossier.

    python tools/build_site.py --dist dist --out site

Copie studio/ (HTML, CSS, JS), les captures de docs/img, le PlusOS_cw.g3a
trouvé dans --dist (s'il existe) et les fichiers de PlusOS Lite. Écrit
data/catalog.json : la liste des jeux (nom, touches, image), des fiches de
cours, des outils, et la taille de chaque fichier téléchargeable.

Le site n'a besoin d'aucun serveur : il peut être ouvert tel quel, ou publié
sur GitHub Pages (seulement si le propriétaire du dépôt le décide).
"""
import argparse
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

# Image de chaque jeu dans docs/img (même nom que le dossier, sauf exceptions).
IMAGES = {"g2048": "2048"}

TOOLS = [
    ("chrono", "Chronomètre", "Stopwatch", "Tours et temps intermédiaires.", "chrono"),
    ("timer", "Minuteur", "Timer", "Compte à rebours avec alarme à l'écran.", None),
    ("convert", "Convertisseur", "Converter", "Longueurs, masses, temps, angles, températures.",
     "convertisseur"),
    ("files", "Fichiers", "Files", "Parcourir les fichiers de la calculatrice (lecture).", None),
]


def c_field(src: str, name: str) -> str:
    """Valeur d'un champ texte « .name = "..." » (chaînes collées réunies)."""
    m = re.search(r"\." + name + r"\s*=\s*((?:\"(?:[^\"\\]|\\.)*\"\s*)+)", src)
    if not m:
        return ""
    parts = re.findall(r"\"((?:[^\"\\]|\\.)*)\"", m.group(1))
    return "".join(parts).replace('\\"', '"').replace("\\n", " ")


def games() -> list[dict]:
    out = []
    order = catalog_order()
    for meta_path in sorted((ROOT / "games").glob("*/game.json")):
        meta = json.loads(meta_path.read_text(encoding="utf-8"))
        gid = meta["id"]
        src = "\n".join(p.read_text(encoding="utf-8") for p in meta_path.parent.glob("*.c"))
        img = IMAGES.get(gid, gid)
        sym = re.search(r"plus_game_t const game_(\w+)", src)
        out.append({
            "_order": order.get(sym.group(1) if sym else gid, 99),
            "id": gid,
            "save_id": meta["save_id"],
            "name": meta["name"],
            "help": {"fr": c_field(src, "help_fr"), "en": c_field(src, "help_en")},
            "image": f"img/{img}.png" if (ROOT / "docs/img" / f"{img}.png").exists() else None,
            "three_d": bool(meta.get("3d")),
        })
    out.sort(key=lambda g: g["_order"])
    for g in out:
        del g["_order"]
    return out


def catalog_order() -> dict:
    """Ordre des tuiles dans le lanceur (launcher/src/catalog.c)."""
    text = (ROOT / "launcher/src/catalog.c").read_text(encoding="utf-8")
    ids = re.findall(r"&game_(\w+) \}", text)
    return {gid: i for i, gid in enumerate(ids)}


def courses() -> list[dict]:
    out = []
    for p in sorted((ROOT / "content/cours").glob("*.pmd")):
        text = p.read_text(encoding="utf-8")
        title = next((l[2:].strip() for l in text.splitlines() if l.startswith("# ")), p.stem)
        sujet = re.search(r"^@sujet:\s*(\w+)", text, re.M)
        ordre = re.search(r"^@ordre:\s*(\d+)", text, re.M)
        niveau = re.search(r"^@niveau:\s*(\w+)", text, re.M)
        img = f"cours_{p.stem}" if (ROOT / "docs/img" / f"cours_{p.stem}.png").exists() else "cours"
        out.append({"id": p.stem, "title": title, "image": f"img/{img}.png",
                    "subject": sujet.group(1) if sujet else "maths",
                    "level": niveau.group(1) if niveau else "1re",
                    "order": int(ordre.group(1)) if ordre else 50})
    levels = ["3e", "2de", "1re", "Tle"]
    return sorted(out, key=lambda c: (levels.index(c["level"]) if c["level"] in levels else 9, c["order"]))


def find_g3a(dist: Path) -> Path | None:
    found = sorted(dist.rglob("PlusOS_cw.g3a"), key=lambda p: p.stat().st_mtime, reverse=True)
    return found[0] if found else None


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Assemble le site PlusOS")
    ap.add_argument("--dist", type=Path, default=ROOT / "dist")
    ap.add_argument("--out", type=Path, default=ROOT / "site")
    args = ap.parse_args(argv)
    out = args.out

    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(ROOT / "studio", out)
    (out / "img").mkdir(exist_ok=True)
    for p in (ROOT / "docs/img").glob("*"):
        if p.suffix in (".png", ".gif"):
            shutil.copy(p, out / "img" / p.name)

    files = out / "files"
    files.mkdir(exist_ok=True)
    g3a = find_g3a(args.dist)
    g3a_info = None
    if g3a:
        shutil.copy(g3a, files / "PlusOS_cw.g3a")
        g3a_info = {"file": "files/PlusOS_cw.g3a", "size": g3a.stat().st_size}
    else:
        print("Attention : pas de PlusOS_cw.g3a dans", args.dist, "(le Studio le signalera)")

    import pack_lite                                    # tools/pack_lite.py
    lite_dir = files / "lite"
    pack_lite.main(["--out", str(lite_dir)])
    lite = [{"file": f"files/lite/{p.name}", "name": p.name, "size": p.stat().st_size}
            for p in sorted(lite_dir.iterdir()) if p.suffix == ".py"]

    cfg = (ROOT / "launcher/PLUSOS.CFG").read_text(encoding="utf-8")
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    data = {
        "version": version,
        "storage_bytes": 4_500_000,
        "g3a": g3a_info,
        "cfg_example": cfg,
        "games": games(),
        "courses": courses(),
        "tools": [{"id": t[0], "name": {"fr": t[1], "en": t[2]}, "help": t[3],
                   "image": f"img/{t[4]}.png" if t[4] else None} for t in TOOLS],
        "lite": lite,
    }
    (out / "data").mkdir(exist_ok=True)
    (out / "data/catalog.json").write_text(json.dumps(data, ensure_ascii=False, indent=1) + "\n",
                                           encoding="utf-8")
    # catalog.js : les mêmes données, pour ouvrir le site sans serveur (file://).
    (out / "data/catalog.js").write_text(
        "window.PLUSOS_CATALOG = " + json.dumps(data, ensure_ascii=False) + ";\n", encoding="utf-8")
    print(f"Site écrit dans {out} : {len(data['games'])} jeux, {len(data['courses'])} fiches, "
          f"{len(lite)} fichiers Lite, g3a {'présent' if g3a_info else 'absent'}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
