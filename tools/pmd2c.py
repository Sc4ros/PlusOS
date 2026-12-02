#!/usr/bin/env python3
"""Convertit les fiches content/cours/*.pmd en launcher/src/courses_data.c.

    python tools/pmd2c.py           # écrit le fichier C
    python tools/pmd2c.py --check   # vérifie qu'il est à jour (CI, tests)

En-tête facultatif d'une fiche (lignes retirées du texte) :
    @niveau: 2de       3e, 2de, 1re ou Tle (les fiches sont rangées par niveau)
    @ordre: 1          position dans le niveau
    @sujet: maths      maths ou physique (choisit l'icône)
    @lite: oui         la fiche va aussi dans PlusOS Lite (voir pmd2lite.py)
La première ligne « # Titre » donne le titre.
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "content" / "cours"
OUT = ROOT / "launcher" / "src" / "courses_data.c"
ICONS = {"maths": "ICON_COURSE_MATH", "physique": "ICON_COURSE_PHYS"}
MAX_COURSES = 64
LEVELS = ["3e", "2de", "1re", "Tle"]


def c_string(text: str) -> str:
    """Chaîne C sur plusieurs lignes, en UTF-8 tel quel."""
    out = []
    for line in text.split("\n"):
        esc = line.replace("\\", "\\\\").replace('"', '\\"')
        out.append(f'        "{esc}\\n"')
    return "\n".join(out)


def parse(path: Path) -> dict:
    meta = {"ordre": "99", "sujet": "maths", "niveau": "1re"}
    body = []
    raw = path.read_text(encoding="utf-8").replace("\r\n", "\n")
    for line in raw.split("\n"):
        if line.startswith("@") and ":" in line:
            key, value = line[1:].split(":", 1)
            meta[key.strip()] = value.strip()
        else:
            body.append(line)
    text = "\n".join(body).strip("\n")
    title = next((l[2:].strip() for l in body if l.startswith("# ")), path.stem)
    sujet = meta["sujet"].lower()
    if sujet not in ICONS:
        raise SystemExit(f"{path.name} : sujet inconnu « {sujet} »")
    level = meta["niveau"]
    if level not in LEVELS:
        raise SystemExit(f"{path.name} : niveau inconnu « {level} » ({', '.join(LEVELS)})")
    return {"id": path.stem, "order": int(meta["ordre"]), "title": title,
            "subject": sujet, "level": level, "text": text}


def generate() -> str:
    courses = sorted((parse(p) for p in SRC.glob("*.pmd")),
                     key=lambda c: (LEVELS.index(c["level"]), c["order"], c["id"]))
    if len(courses) > MAX_COURSES:
        raise SystemExit(f"Trop de fiches ({len(courses)} > {MAX_COURSES})")
    parts = [
        "// Fichier produit par tools/pmd2c.py à partir de content/cours/*.pmd.",
        "// Ne pas modifier à la main : modifier les fiches, puis relancer le script.",
        '#include "lc.h"',
        "",
        "lc_course_t const lc_courses[] = {",
    ]
    for c in courses:
        parts.append("    {")
        parts.append(f'        "{c["id"]}", "{c["title"]}", {ICONS[c["subject"]]}, "{c["level"]}",')
        parts.append(c_string(c["text"]))
        parts.append("    },")
    parts += [
        "};",
        "",
        f"int const lc_course_count = {len(courses)};",
        "",
    ]
    return "\n".join(parts)


def main() -> int:
    code = generate()
    if "--check" in sys.argv:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != code:
            print(f"{OUT.relative_to(ROOT)} n'est pas à jour : lancer python tools/pmd2c.py")
            return 1
        print("courses_data.c est à jour")
        return 0
    OUT.write_bytes(code.encode("utf-8"))
    print(f"{OUT.relative_to(ROOT)} écrit")
    return 0


if __name__ == "__main__":
    sys.exit(main())
