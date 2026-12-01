#!/usr/bin/env python3
"""Crée le squelette d'un nouveau jeu PlusOS et l'inscrit dans le lanceur.

    python tools/new_game.py course "Course folle" "Crazy race"

Crée games/<id>/ (code C prêt à compiler, README.md, game.json), puis
l'ajoute à games/game.h, launcher/CMakeLists.txt et launcher/src/catalog.c
(aux lignes repères « tools/new_game.py »). Le jeu créé est jouable tout de
suite : un point à attraper avant la fin du temps. Il ne reste qu'à le
remplacer par le vrai jeu (voir docs/make-a-game.md).
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

TEMPLATE = r'''// {name_fr} (PlusOS) : {help_fr}
//
// Squelette créé par tools/new_game.py : attrape le point avec les flèches
// avant la fin du temps. Remplace ce jeu par le tien (docs/make-a-game.md).
#include "../game.h"
#include <string.h>

static struct {{
    int x, y;            /* joueur */
    int tx, ty;          /* cible */
    int32_t score;
    uint32_t now_ms;
    bool over;
}} s;

static void place_target(void)
{{
    s.tx = PLUS_SAFE_X + 20 + (int)plus_rand_range(PLUS_SAFE_W - 40);
    s.ty = PLUS_UI_BAR_H + 20 + (int)plus_rand_range(PLUS_H - PLUS_UI_BAR_H - 40);
}}

static void {id}_start(void)
{{
    memset(&s, 0, sizeof s);
    s.x = PLUS_W / 2;
    s.y = PLUS_H / 2;
    place_target();
}}

static void {id}_key(plus_key_t key, bool repeat)
{{
    (void)repeat;
    int step = 6;
    if(key == PLUS_KEY_LEFT) s.x -= step;
    if(key == PLUS_KEY_RIGHT) s.x += step;
    if(key == PLUS_KEY_UP) s.y -= step;
    if(key == PLUS_KEY_DOWN) s.y += step;
    int dx = s.x - s.tx, dy = s.y - s.ty;
    if(dx * dx + dy * dy < 100) {{
        s.score++;
        place_target();
    }}
}}

static bool {id}_step(uint32_t now)
{{
    s.now_ms = now;
    if(now > 30000) s.over = true;          /* 30 secondes de jeu */
    return true;
}}

static void {id}_draw(void)
{{
    plus_ui_clear();
    game_hud(PLUS_TR("{name_fr}", "{name_en}"), s.score);
    plus_gfx_fill_circle(s.tx, s.ty, 5, PLUS_RGB(230, 70, 80));
    plus_gfx_fill_circle(s.x, s.y, 7, plus_ui_theme()->accent);
    plus_textf(PLUS_SAFE_X + 4, PLUS_H - 14, plus_ui_theme()->muted,
        PLUS_TR("Temps : %lu s", "Time: %lu s"),
        (unsigned long)((30000 - (s.now_ms < 30000 ? s.now_ms : 30000)) / 1000));
}}

static int32_t {id}_score(void) {{ return s.score; }}
static bool {id}_over(void) {{ return s.over; }}

plus_game_t const game_{id} = {{
    .save_id = "{save_id}",
    .name_fr = "{name_fr}", .name_en = "{name_en}",
    .help_fr = "{help_fr}",
    .help_en = "{help_en}",
    .start = {id}_start, .key = {id}_key, .step = {id}_step,
    .draw = {id}_draw, .score = {id}_score, .over = {id}_over,
}};
'''

README = """# {name_fr}

Jeu PlusOS créé avec `tools/new_game.py`.

| | |
|---|---|
| Dossier | `games/{id}/` |
| Section de sauvegarde | `{save_id}` (record) |
| Touches | Flèches (à adapter) |

Le guide pour écrire le jeu : [docs/make-a-game.md](../../docs/make-a-game.md).
"""


def insert_before(path: Path, marker: str, line: str) -> None:
    text = path.read_text(encoding="utf-8")
    if line.strip() in text:
        return                                    # déjà inscrit
    idx = text.find(marker)
    if idx < 0:
        raise SystemExit(f"Repère « {marker} » introuvable dans {path}")
    start = text.rfind("\n", 0, idx) + 1         # début de la ligne du repère
    text = text[:start] + line + "\n" + text[start:]
    path.write_bytes(text.encode("utf-8"))


def c_string(s: str) -> str:
    return s.replace("\\", "\\\\").replace('"', '\\"')


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("id", help="identifiant : lettres minuscules et chiffres (ex. course)")
    ap.add_argument("name_fr", help="nom affiché en français")
    ap.add_argument("name_en", nargs="?", help="nom affiché en anglais")
    ap.add_argument("--root", type=Path, default=ROOT, help=argparse.SUPPRESS)
    args = ap.parse_args(argv)

    gid = args.id
    if not re.fullmatch(r"[a-z][a-z0-9]{1,14}", gid):
        print("L'identifiant doit faire 2 à 15 caractères : lettres minuscules et chiffres.")
        return 2
    root = args.root
    folder = root / "games" / gid
    if folder.exists():
        print(f"{folder.relative_to(root)} existe déjà.")
        return 1
    name_en = args.name_en or args.name_fr
    values = {
        "id": gid,
        "save_id": gid.upper()[:11],
        "name_fr": c_string(args.name_fr),
        "name_en": c_string(name_en),
        "help_fr": "Attrape le point rouge avec les flèches avant la fin du temps.",
        "help_en": "Catch the red dot with the arrows before time runs out.",
    }
    folder.mkdir(parents=True)
    (folder / f"{gid}.c").write_bytes(TEMPLATE.format(**values).encode("utf-8"))
    (folder / "README.md").write_bytes(README.format(**values).encode("utf-8"))
    meta = {"id": gid, "save_id": values["save_id"],
            "name": {"fr": args.name_fr, "en": name_en},
            "category": "games", "builtin": True}
    (folder / "game.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2) + "\n",
                                      encoding="utf-8")

    insert_before(root / "games" / "game.h", "tools/new_game.py : nouveaux jeux",
                  f"extern plus_game_t const game_{gid};")
    insert_before(root / "launcher" / "CMakeLists.txt", "tools/new_game.py : nouveaux jeux",
                  f"  ${{GAMES_DIR}}/{gid}/{gid}.c")
    insert_before(root / "launcher" / "src" / "catalog.c", "tools/new_game.py : nouvelles fonctions",
                  f"static void open_{gid}(void) {{ lc_open_game(&game_{gid}); }}")
    insert_before(root / "launcher" / "src" / "catalog.c", "tools/new_game.py : nouvelles tuiles",
                  f'    {{ "{values["name_fr"]}", "{values["name_en"]}", CAT_GAMES, ICON_DEMO, 0, '
                  f'open_{gid}, NULL, &game_{gid} }},')
    print(f"Jeu créé : games/{gid}/ et inscrit dans le lanceur.")
    print("Compile (cmake --build build-pc) : il apparaît dans l'onglet Jeux.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
