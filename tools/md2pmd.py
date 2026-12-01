#!/usr/bin/env python3
"""Convertit un fichier Markdown classique en fiche .pmd pour PlusOS.

    python tools/md2pmd.py cours.md content/cours/ma_fiche.pmd --sujet maths

Ce qui est gardé : titres (# et ##, les niveaux plus profonds deviennent
des sections), listes (- * + et 1.), citations (> devient un encadré),
**gras**, formules $...$ et $$...$$. Ce qui est simplifié : *italique* et
`code` deviennent du texte normal, les liens gardent leur texte, les images
et les tableaux sont retirés (avec un avertissement). Les paragraphes sur
plusieurs lignes sont réunis sur une seule ligne, comme le veut le format.
"""
import argparse
import re
import sys
from pathlib import Path

REPLACE = {"’": "'", "‘": "'", "“": "«", "”": "»", "…": "...", "œ": "oe", "Œ": "OE",
           "–": "-", "—": "-", " ": " ", "Ê": "E", "Î": "I", "Ô": "O"}


def inline(s: str) -> str:
    for a, b in REPLACE.items():
        s = s.replace(a, b)
    s = re.sub(r"!\[[^\]]*\]\([^)]*\)", "", s)                  # images
    s = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", s)              # liens -> texte
    s = re.sub(r"`([^`]+)`", r"\1", s)                          # code
    s = re.sub(r"(?<!\*)\*(?!\*)([^*]+)(?<!\*)\*(?!\*)", r"\1", s)   # *italique*
    s = re.sub(r"(?<!_)_(?!_)([^_$]+)(?<!_)_(?!_)", r"\1", s)
    s = s.replace("__", "**")
    return s.strip()


def convert(md: str, sujet: str, ordre: int, warn=print) -> str:
    out = [f"@ordre: {ordre}", f"@sujet: {sujet}"]
    para: list[str] = []
    title_done = False

    def flush():
        if para:
            out.append(inline(" ".join(para)))
            para.clear()

    in_display = False
    display: list[str] = []
    for raw in md.replace("\r\n", "\n").split("\n"):
        line = raw.rstrip()
        if in_display:
            if line.strip().endswith("$$"):
                display.append(line.strip()[:-2])
                out.append("$$" + " ".join(x.strip() for x in display if x.strip()) + "$$")
                in_display, display = False, []
            else:
                display.append(line)
            continue
        stripped = line.strip()
        if stripped.startswith("$$") and not (stripped.endswith("$$") and len(stripped) > 2):
            flush()
            in_display, display = True, [stripped[2:]]
            continue
        if not stripped:
            flush()
            if out and out[-1] != "":
                out.append("")
            continue
        m = re.match(r"^(#{1,6})\s+(.*)", stripped)
        if m:
            flush()
            level, text = len(m.group(1)), inline(m.group(2))
            if level == 1 and not title_done:
                out.append("# " + text)
                title_done = True
            else:
                out.append("## " + text)
            continue
        if stripped.startswith("|"):
            warn(f"tableau retiré : {stripped[:40]}")
            continue
        m = re.match(r"^([-*+]|\d+[.)])\s+(.*)", stripped)
        if m:
            flush()
            out.append("- " + inline(m.group(2)))
            continue
        if stripped.startswith(">"):
            flush()
            out.append("> " + inline(stripped.lstrip("> ")))
            continue
        if stripped.startswith("$$") and stripped.endswith("$$"):
            flush()
            out.append(stripped)
            continue
        para.append(stripped)
    flush()
    if not title_done:
        warn("pas de titre « # » : ajoute-en un en première ligne")
    while out and out[-1] == "":
        out.pop()
    return "\n".join(out) + "\n"


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Markdown -> fiche .pmd")
    ap.add_argument("source", type=Path)
    ap.add_argument("dest", type=Path)
    ap.add_argument("--sujet", default="maths", choices=["maths", "physique"])
    ap.add_argument("--ordre", type=int, default=50)
    args = ap.parse_args(argv)
    text = convert(args.source.read_text(encoding="utf-8"), args.sujet, args.ordre,
                   warn=lambda m: print("Attention :", m))
    args.dest.write_bytes(text.encode("utf-8"))
    print(f"{args.dest} écrit. Lance ensuite : python tools/pmd2c.py")
    return 0


if __name__ == "__main__":
    sys.exit(main())
