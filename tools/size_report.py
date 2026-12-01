#!/usr/bin/env python3
"""Rapport de taille de PlusOS : poids des .g3a et de chaque jeu.

    python tools/size_report.py                      # dist/*.g3a
    python tools/size_report.py --build build/launcher-cw --budget 1572864

Pour chaque fichier objet du dossier de compilation, donne la taille du code
et des données (avec sh-elf-size s'il est installé, sinon la taille du
fichier objet). Échoue (code 1) si PlusOS_*.g3a dépasse le budget : il faut
laisser de la place sur les 4,5 Mo de stockage, et l'add-in est copié en RAM.
"""
import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_BUDGET = 1536 * 1024


def human(n: int) -> str:
    return f"{n / 1024:7.1f} Kio"


def object_sizes(build: Path) -> list[tuple[str, int]]:
    objs = [p for p in build.rglob("*") if p.suffix in (".o", ".obj")]
    tool = shutil.which("sh-elf-size")
    out = []
    for p in objs:
        size = p.stat().st_size
        if tool:
            r = subprocess.run([tool, str(p)], capture_output=True, text=True)
            m = re.search(r"^\s*(\d+)\s+(\d+)\s+(\d+)", r.stdout, re.M)
            if m:
                size = int(m.group(1)) + int(m.group(2))     # texte + données
        name = p.name.split(".")[0]
        out.append((name, size))
    return sorted(out, key=lambda x: -x[1])


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Rapport de taille de PlusOS")
    ap.add_argument("--dist", type=Path, default=ROOT / "dist")
    ap.add_argument("--build", type=Path, help="dossier de compilation du lanceur")
    ap.add_argument("--budget", type=int, default=DEFAULT_BUDGET)
    args = ap.parse_args(argv)

    status = 0
    g3as = sorted(args.dist.glob("*.g3a"))
    if g3as:
        print("Add-ins")
        for p in g3as:
            size = p.stat().st_size
            flag = ""
            if p.name.startswith("PlusOS_"):
                pct = size * 100 // args.budget
                flag = f"  {pct} % du budget ({human(args.budget).strip()})"
                if size > args.budget:
                    flag += "  TROP GROS"
                    status = 1
            print(f"  {p.name:24} {human(size)}{flag}")
    if args.build and args.build.exists():
        print("Code par fichier source (texte + données)")
        total = 0
        for name, size in object_sizes(args.build):
            total += size
            print(f"  {name:24} {human(size)}")
        print(f"  {'total':24} {human(total)}")
    if not g3as and not args.build:
        print("Rien à mesurer : compile d'abord (tools/build_g3a.sh).")
    return status


if __name__ == "__main__":
    sys.exit(main())
