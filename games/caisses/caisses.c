// Caisses (PlusOS) : pousse toutes les caisses sur les cibles. Niveaux
// originaux ; les tests vérifient que chacun a une solution.
// Flèches : marcher et pousser. DEL : annuler. EXE : recommencer le niveau.
#include "caisses.h"
#include <string.h>

#define CELL 18

static struct caisses_state s;

struct caisses_state *caisses_state(void) { return &s; }

/* Niveaux : # mur, . cible, $ caisse, * caisse sur cible, @ joueur,
   + joueur sur cible. Lignes séparées par '|'. */
char const *const ca_levels[] = {
    "#######|#     #|# @$ .#|#     #|#######",
    "########|#  .   #|# $$ @ #|#  .   #|########",
    "#########|#.  #   #|#   $ @ #|# $  ## #|#.      #|#########",
    "  ######|  #    #|###$## #|# .  $ #|# .$@  #|#  .####|#####",
    "#######|#. .  #|# $$  #|#  $@ #|#   . #|#######",
    "########|#  #   #|# $..$ #|#  ##  #|# $..$ #|#   @  #|########",
    " ######|##    #|#  $# #|# . $ ##|## .$. #| #  @  #| #######",
    "#########|#   #   #|# $ . $ #|## .@. ##|# $ . $ #|#   #   #|#########",
};
int const CA_LEVELS = (int)(sizeof ca_levels / sizeof *ca_levels);

void caisses_load(int level)
{
    if(level < 0) level = 0;
    if(level >= CA_LEVELS) level = CA_LEVELS - 1;
    memset(s.cell, CA_OUT, sizeof s.cell);
    memset(s.goal, 0, sizeof s.goal);
    memset(s.box, 0, sizeof s.box);
    s.level = level;
    s.w = s.h = 0;
    int x = 0, y = 0;
    for(char const *p = ca_levels[level]; ; p++) {
        if(*p == '|' || *p == 0) {
            if(x > s.w) s.w = x;
            y++;
            x = 0;
            if(*p == 0) break;
            continue;
        }
        if(x >= CA_W || y >= CA_H) continue;
        char c = *p;
        s.cell[y][x] = c == '#' ? CA_WALL : c == ' ' ? CA_FLOOR : CA_FLOOR;
        if(c == '.' || c == '*' || c == '+') s.goal[y][x] = true;
        if(c == '$' || c == '*') s.box[y][x] = true;
        if(c == '@' || c == '+') { s.px = x; s.py = y; }
        x++;
    }
    s.h = y;
    /* Les espaces au bord, hors des murs, ne sont pas du sol (dessin). */
    for(int yy = 0; yy < s.h; yy++) {
        for(int xx = 0; xx < s.w && s.cell[yy][xx] != CA_WALL; xx++) s.cell[yy][xx] = CA_OUT;
        for(int xx = s.w - 1; xx >= 0 && s.cell[yy][xx] != CA_WALL; xx--) s.cell[yy][xx] = CA_OUT;
    }
    s.moves = s.pushes = 0;
    s.nundo = 0;
    s.solved = false;
}

bool caisses_is_solved(void)
{
    for(int y = 0; y < s.h; y++)
        for(int x = 0; x < s.w; x++)
            if(s.box[y][x] && !s.goal[y][x]) return false;
    return true;
}

static bool free_cell(int x, int y)
{
    return x >= 0 && y >= 0 && x < CA_W && y < CA_H && s.cell[y][x] == CA_FLOOR && !s.box[y][x];
}

bool caisses_move(int dx, int dy)
{
    if(s.solved || s.over) return false;
    int nx = s.px + dx, ny = s.py + dy;
    if(nx < 0 || ny < 0 || nx >= CA_W || ny >= CA_H || s.cell[ny][nx] != CA_FLOOR) return false;
    int bx = -1, by = -1;
    if(s.box[ny][nx]) {
        if(!free_cell(nx + dx, ny + dy)) return false;
        s.box[ny][nx] = false;
        s.box[ny + dy][nx + dx] = true;
        bx = nx;
        by = ny;
        s.pushes++;
    }
    if(s.nundo == CA_UNDO) {
        memmove(s.undo, s.undo + 1, (CA_UNDO - 1) * sizeof *s.undo);
        s.nundo--;
    }
    s.undo[s.nundo].px = (int8_t)s.px;
    s.undo[s.nundo].py = (int8_t)s.py;
    s.undo[s.nundo].bx = (int8_t)bx;
    s.undo[s.nundo].by = (int8_t)by;
    s.nundo++;
    s.px = nx;
    s.py = ny;
    s.moves++;
    if(caisses_is_solved()) {
        s.solved = true;
        s.done++;
        if(s.level == CA_LEVELS - 1) s.over = true;
    }
    return true;
}

bool caisses_undo(void)
{
    if(s.nundo == 0 || s.solved) return false;
    s.nundo--;
    int dx = s.px - s.undo[s.nundo].px, dy = s.py - s.undo[s.nundo].py;
    if(s.undo[s.nundo].bx >= 0) {
        int bx = s.undo[s.nundo].bx, by = s.undo[s.nundo].by;
        s.box[by + dy][bx + dx] = false;
        s.box[by][bx] = true;
        s.pushes--;
    }
    s.px = s.undo[s.nundo].px;
    s.py = s.undo[s.nundo].py;
    s.moves--;
    return true;
}

static void caisses_start(void)
{
    memset(&s, 0, sizeof s);
    caisses_load(0);
}

static void caisses_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    if(s.solved) {
        /* Niveau réussi : OK passe au suivant. */
        if(!repeat && (key == PLUS_KEY_OK || key == PLUS_KEY_EXE)) caisses_load(s.level + 1);
        return;
    }
    switch(key) {
    case PLUS_KEY_UP: caisses_move(0, -1); break;
    case PLUS_KEY_DOWN: caisses_move(0, 1); break;
    case PLUS_KEY_LEFT: caisses_move(-1, 0); break;
    case PLUS_KEY_RIGHT: caisses_move(1, 0); break;
    case PLUS_KEY_DEL: caisses_undo(); break;
    case PLUS_KEY_EXE: if(!repeat) caisses_load(s.level); break;
    default: break;
    }
}

static bool caisses_step(uint32_t now)
{
    (void)now;
    return false;
}

static void caisses_draw(void)
{
    plus_color_t bg = PLUS_RGB(40, 36, 52);
    plus_gfx_clear(bg);
    game_hud(PLUS_TR("Caisses", "Crates"), s.done);
    int ox = PLUS_W / 2 - s.w * CELL / 2 - 60, oy = PLUS_UI_BAR_H + (PLUS_H - PLUS_UI_BAR_H - s.h * CELL) / 2;
    for(int y = 0; y < s.h; y++) {
        for(int x = 0; x < s.w; x++) {
            int px = ox + x * CELL, py = oy + y * CELL;
            if(s.cell[y][x] == CA_WALL) {
                plus_gfx_fill_rect(px, py, CELL, CELL, PLUS_RGB(120, 100, 140));
                plus_gfx_hline(px, px + CELL - 1, py, PLUS_RGB(160, 140, 180));
                plus_gfx_hline(px, px + CELL - 1, py + CELL / 2, PLUS_RGB(90, 76, 110));
                plus_gfx_vline(px + (y % 2 ? CELL / 2 : 2), py, py + CELL / 2, PLUS_RGB(90, 76, 110));
            }
            else if(s.cell[y][x] == CA_FLOOR) {
                plus_gfx_fill_rect(px, py, CELL, CELL, PLUS_RGB(222, 212, 190));
                plus_gfx_rect(px, py, CELL, CELL, PLUS_RGB(206, 194, 170));
                if(s.goal[y][x]) {
                    plus_gfx_circle(px + CELL / 2, py + CELL / 2, 5, PLUS_RGB(220, 70, 80));
                    plus_gfx_fill_circle(px + CELL / 2, py + CELL / 2, 2, PLUS_RGB(220, 70, 80));
                }
            }
            if(s.box[y][x]) {
                plus_color_t c = s.goal[y][x] ? PLUS_RGB(90, 180, 90) : PLUS_RGB(200, 140, 70);
                plus_gfx_fill_round_rect(px + 2, py + 2, CELL - 4, CELL - 4, 2, c);
                plus_gfx_rect(px + 4, py + 4, CELL - 8, CELL - 8, plus_color_mix(c, PLUS_BLACK, 80));
                plus_gfx_line(px + 4, py + 4, px + CELL - 5, py + CELL - 5, plus_color_mix(c, PLUS_BLACK, 80));
            }
        }
    }
    /* Joueur */
    int cx = ox + s.px * CELL + CELL / 2, cy = oy + s.py * CELL + CELL / 2;
    plus_gfx_fill_circle(cx, cy - 3, 3, PLUS_RGB(250, 210, 160));
    plus_gfx_fill_round_rect(cx - 4, cy + 1, 9, 7, 2, PLUS_RGB(60, 110, 220));

    /* Panneau */
    plus_color_t ink = PLUS_RGB(230, 226, 240), muted = PLUS_RGB(160, 150, 180);
    int px = PLUS_SAFE_X + PLUS_SAFE_W - 116;
    plus_textf(px, PLUS_UI_BAR_H + 12, ink, PLUS_TR("Niveau %d/%d", "Level %d/%d"), s.level + 1, CA_LEVELS);
    plus_textf(px, PLUS_UI_BAR_H + 30, muted, PLUS_TR("Pas : %d", "Moves: %d"), s.moves);
    plus_textf(px, PLUS_UI_BAR_H + 44, muted, PLUS_TR("Poussées : %d", "Pushes: %d"), s.pushes);
    plus_ui_text_wrap(px, PLUS_UI_BAR_H + 70, 110, muted,
        PLUS_TR("Flèches : bouger\nDEL : annuler\nEXE : recommencer",
                "Arrows: move\nDEL: undo\nEXE: restart"));
    if(s.solved && !s.over)
        plus_ui_dialog(PLUS_TR("Bravo !", "Well done!"),
            PLUS_TR("Toutes les caisses sont rangées.", "Every crate is in place."),
            PLUS_TR("OK niveau suivant", "OK next level"));
}

static int32_t caisses_score(void) { return s.done; }
static bool caisses_over(void) { return s.over; }
static bool caisses_won(void) { return s.over; }

plus_game_t const game_caisses = {
    .save_id = "CAISSES",
    .name_fr = "Caisses", .name_en = "Crates",
    .help_fr = "Pousse chaque caisse sur une cible rouge. On ne peut que "
               "pousser, jamais tirer. DEL annule un pas, EXE recommence.",
    .help_en = "Push every crate onto a red target. You can only push, never "
               "pull. DEL undoes a move, EXE restarts.",
    .start = caisses_start, .key = caisses_key, .step = caisses_step,
    .draw = caisses_draw, .score = caisses_score, .over = caisses_over,
    .won = caisses_won, .repeat_first_ms = 250, .repeat_next_ms = 120,
};
