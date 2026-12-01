#!/usr/bin/env python3
"""Transforme KEYS.TXT (écrit par Hello Math+) en docs/KEYS.md.

    python tools/keys_to_md.py chemin/vers/KEYS.TXT            # écrit docs/KEYS.md
    python tools/keys_to_md.py KEYS.TXT -o autre.md
    python tools/keys_to_md.py --template                      # version « non confirmée »

Format de KEYS.TXT : lignes « # clé=valeur » puis
« libellé;vu(0/1);code_hex;nom_gint;rangée;colonne ».
"""
from __future__ import annotations

import argparse
import datetime as dt
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = ROOT / "docs" / "KEYS.md"

# Hypothèse tirée du clavier CG100 de gint (src/keysc/keydev.c, fork épinglé),
# utilisée tant qu'aucun KEYS.TXT n'a été relevé sur la calculatrice.
# Les codes Python casioplot viennent de docs/RESEARCH.md §7.
TEMPLATE = [
    ("ON", "KEY_ON", 0xA6, None), ("HOME", "KEY_HOME", 0x84, 12),
    ("TAB <", "KEY_PREVTAB", 0xA7, 13), ("FLECHE HAUT", "KEY_UP", 0x86, 14),
    ("TAB >", "KEY_NEXTTAB", 0xA8, 15), ("PAGE HAUT", "KEY_PAGEUP", 0xA9, 16),
    ("SETTINGS", "KEY_SETTINGS", 0xAB, 21), ("BACK", "KEY_BACK", 0x74, 22),
    ("FLECHE GAUCHE", "KEY_LEFT", 0x85, 23), ("OK", "KEY_OK", 0xAC, 24),
    ("FLECHE DROITE", "KEY_RIGHT", 0x76, 25), ("PAGE BAS", "KEY_PAGEDOWN", 0xAA, 26),
    ("SHIFT", "KEY_SHIFT", 0x81, 31), ("ALPHA", "KEY_ALPHA", 0x71, 32),
    ("VARIABLE", "KEY_VARS", 0x83, 33), ("FLECHE BAS", "KEY_DOWN", 0x75, 34),
    ("CATALOG", "KEY_CATALOG", 0xAD, 35), ("TOOLS (...)", "KEY_TOOLS", 0x82, 36),
    ("7", "KEY_7", 0x41, 61), ("8", "KEY_8", 0x42, 62), ("9", "KEY_9", 0x43, 63),
    ("4", "KEY_4", 0x31, 71), ("5", "KEY_5", 0x32, 72), ("6", "KEY_6", 0x33, 73),
    ("1", "KEY_1", 0x21, 81), ("2", "KEY_2", 0x22, 82), ("3", "KEY_3", 0x23, 83),
    ("0", "KEY_0", 0x11, 91), ("EXE", "KEY_EXE", 0x15, 95),
]
CONFIRMED_PY = {14, 21, 23, 24, 25, 34, 61, 62, 63, 71, 72, 73, 81, 82, 83, 91, 95}


@dataclass
class Key:
    label: str
    seen: bool
    code: str
    name: str
    row: str
    col: str


def parse(path: Path) -> tuple[dict[str, str], list[Key]]:
    meta: dict[str, str] = {}
    keys: list[Key] = []
    # La calculatrice écrit de l'ASCII ; on tolère un éventuel octet bizarre.
    for raw in path.read_text(encoding="latin-1").splitlines():
        line = raw.strip()
        if not line:
            continue
        if line.startswith("#"):
            body = line[1:].strip()
            if "=" in body:
                k, v = body.split("=", 1)
                meta[k.strip()] = v.strip()
            continue
        parts = line.split(";")
        if len(parts) != 6:
            raise ValueError(f"Ligne invalide dans {path} : {raw!r}")
        label, seen, code, name, row, col = parts
        keys.append(Key(label, seen == "1", code, name, row, col))
    if not keys:
        raise ValueError(f"Aucune touche dans {path}")
    return meta, keys


def render_measured(meta: dict[str, str], keys: list[Key], source: str) -> str:
    seen = sum(k.seen for k in keys)
    out = [
        "# Clavier de la Graph Math+ (relevé sur la calculatrice)",
        "",
        f"Généré par `tools/keys_to_md.py` le {dt.date.today():%d/%m/%Y} à partir de `{source}`.",
        "",
        f"- Modèle : {meta.get('model', '?')}",
        f"- OS interne : {meta.get('os', '?')} (API gint {meta.get('api', '?')})",
        f"- Touches vues : {seen} / {len(keys)}",
        "",
        "| Libellé demandé | Vue | Code gint | Nom gint | Rangée | Colonne |",
        "|---|---|---|---|---|---|",
    ]
    for k in keys:
        out.append(
            f"| {k.label} | {'oui' if k.seen else '**non**'} | {k.code or '-'} | "
            f"{k.name or '-'} | {k.row or '-'} | {k.col or '-'} |"
        )
    out += [
        "",
        "« Non » veut dire : aucun appui pendant 10 s (touche absente, ou capturée par l'OS).",
        "Si un nom gint ne correspond pas au libellé, c'est un écart à signaler dans `docs/RESEARCH.md`.",
        "",
    ]
    return "\n".join(out)


def render_template() -> str:
    out = [
        "# Clavier de la Graph Math+ (NON CONFIRMÉ)",
        "",
        "Ce tableau est une **hypothèse** tirée du code de gint et d'un blog pour Python.",
        "Il sera remplacé par le relevé de Hello Math+ (test guidé → `KEYS.TXT` →",
        "`python tools/keys_to_md.py KEYS.TXT`).",
        "",
        "| Touche | Constante gint | Code gint | Code `casioplot.getkey()` |",
        "|---|---|---|---|",
    ]
    for label, const, code, py in TEMPLATE:
        if py is None:
            pys = "aucun"
        else:
            pys = f"{py}" + ("" if py in CONFIRMED_PY else " (déduit)")
        out.append(f"| {label} | `{const}` | 0x{code:02x} | {pys} |")
    out += [
        "",
        "AC/ON n'a pas de code en Python. En C, gint l'appelle `KEY_ACON` (0x07).",
        "Les touches de la ligne X,θ,t … EXP et sin/cos/tan/( ) restent à relever.",
        "",
    ]
    return "\n".join(out)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("keys_txt", nargs="?", type=Path, help="fichier KEYS.TXT copié depuis la calculatrice")
    ap.add_argument("-o", "--output", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--template", action="store_true", help="écrire la version non confirmée")
    args = ap.parse_args(argv)

    if args.template:
        text = render_template()
    elif args.keys_txt:
        try:
            meta, keys = parse(args.keys_txt)
        except (OSError, ValueError) as e:
            print(f"Erreur : {e}", file=sys.stderr)
            return 1
        text = render_measured(meta, keys, args.keys_txt.name)
    else:
        ap.error("donner un KEYS.TXT ou --template")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(text, encoding="utf-8")
    print(f"Écrit : {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
