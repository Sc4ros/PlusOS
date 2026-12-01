#!/usr/bin/env python3
"""Prépare PlusOS Lite pour la calculatrice : dist/plusos-lite/.

    python tools/pack_lite.py

Copie python/lite/*.py avec des fins de ligne CR+LF (format de l'appli
Python de la Graph Math+) et ajoute LISEZMOI.txt. Il suffit ensuite de
copier le dossier à la racine de la calculatrice (mode clé USB).
"""
import argparse
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "python" / "lite"
OUT = ROOT / "dist" / "plusos-lite"

README = """PlusOS Lite - jeux et fiches pour la Graph Math+ (sans MPM)
=============================================================

Installer
1. Branche la calculatrice en USB et choisis le mode cle USB.
2. Copie tous les fichiers .py de ce dossier a la racine de la calculatrice.
3. Ejecte la calculatrice proprement.
4. Sur la calculatrice : application Python, ouvre plusos.py, puis lance-le.

Jouer
- OK : ouvrir le menu ; fleches : choisir ; BACK : revenir.
- Jeux : Snake, 2048, Morpion, Demineur, Envol. Fiches de cours.
- Code secret : sur l'ecran d'accueil, tape 1 7 2 9 (modifiable dans plusos.py).

Premier essai
Lance d'abord diag.py : il indique si la lecture du clavier fonctionne comme
prevu et donne les codes des touches. Envoie les resultats aux auteurs.

PlusOS Lite ne fonctionne pas en mode examen et ne cherche pas a s'y cacher.
Logiciel libre (GPL-3.0).
"""


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Prépare PlusOS Lite")
    ap.add_argument("--out", type=Path, default=OUT)
    out = ap.parse_args(argv).out
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    for p in sorted(SRC.glob("*.py")):
        text = p.read_bytes().decode("ascii").replace("\r\n", "\n")
        (out / p.name).write_bytes(text.replace("\n", "\r\n").encode("ascii"))
    (out / "LISEZMOI.txt").write_bytes(README.replace("\n", "\r\n").encode("ascii"))
    print(f"PlusOS Lite -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
