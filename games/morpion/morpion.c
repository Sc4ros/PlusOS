// Morpion (PlusOS) : aligne trois croix avant l'ordinateur.
// Une série de manches : victoire +3, nul +1 ; la série s'arrête à la
// première défaite. L'ordinateur joue bien mais se trompe parfois.
#include "morpion.h"
#include <string.h>

#define CELL 56
#define BX (PLUS_SAFE_X + 30)
#define BY (PLUS_UI_BAR_H + 12)
#define CPU_DELAY 350

static struct morpion_state s;

struct morpion_state *morpion_state(void) { return &s; }

static int const lines[8][3] = {
    {0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6}, {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6},
};

int morpion_winner(uint8_t const c[9], int line[3])
{
    for(int i = 0; i < 8; i++) {
        uint8_t a = c[lines[i][0]];
        if(a && a == c[lines[i][1]] && a == c[lines[i][2]]) {
            if(line) memcpy(line, lines[i], sizeof lines[i]);
            return a;
        }
    }
    for(int i = 0; i < 9; i++) if(!c[i]) return 0;
    return 3;
}

/* Minimax complet (9 cases : quelques milliers de positions au plus). */
static int minimax(uint8_t c[9], int who, int depth)
{
    int w = morpion_winner(c, NULL);
    if(w == MP_CPU) return 10 - depth;
    if(w == MP_PLAYER) return depth - 10;
    if(w == 3) return 0;
    int best = who == MP_CPU ? -100 : 100;
    for(int i = 0; i < 9; i++) {
        if(c[i]) continue;
        c[i] = (uint8_t)who;
        int v = minimax(c, who == MP_CPU ? MP_PLAYER : MP_CPU, depth + 1);
        c[i] = MP_EMPTY;
        if(who == MP_CPU ? v > best : v < best) best = v;
    }
    return best;
}

/* Case qui fait gagner who tout de suite, ou -1. */
static int winning_move(uint8_t c[9], int who)
{
    for(int i = 0; i < 9; i++) {
        if(c[i]) continue;
        c[i] = (uint8_t)who;
        bool win = morpion_winner(c, NULL) == who;
        c[i] = MP_EMPTY;
        if(win) return i;
    }
    return -1;
}

int morpion_cpu_move(uint8_t const cell[9], bool mistakes)
{
    uint8_t c[9];
    memcpy(c, cell, sizeof c);
    int m = winning_move(c, MP_CPU);
    if(m >= 0) return m;
    m = winning_move(c, MP_PLAYER);
    if(m >= 0) return m;

    int free_cells[9], n = 0;
    for(int i = 0; i < 9; i++) if(!c[i]) free_cells[n++] = i;
    if(n == 0) return -1;
    /* Une fois sur quatre, un coup au hasard : l'ordinateur est battable. */
    if(mistakes && plus_rand_range(4) == 0)
        return free_cells[plus_rand_range((uint32_t)n)];

    int best = -1000, best_moves[9], nb = 0;
    for(int k = 0; k < n; k++) {
        int i = free_cells[k];
        c[i] = MP_CPU;
        int v = minimax(c, MP_PLAYER, 1);
        c[i] = MP_EMPTY;
        if(v > best) { best = v; nb = 0; }
        if(v == best) best_moves[nb++] = i;
    }
    return best_moves[mistakes ? plus_rand_range((uint32_t)nb) : 0];
}

static void new_round(void)
{
    memset(s.cell, 0, sizeof s.cell);
    s.cursor = 4;
    s.round++;
    s.result = 0;
    s.line[0] = -1;
    /* Les manches paires commencent par l'ordinateur. */
    if(s.round % 2 == 0) {
        s.phase = MP_CPU_WAIT;
        s.cpu_at = s.now_ms + CPU_DELAY;
    }
    else {
        s.phase = MP_PLAYING;
    }
}

/* Après chaque coup : fin de manche ? */
static bool check_end(void)
{
    int w = morpion_winner(s.cell, s.line);
    if(!w) return false;
    if(w != 1 && w != 2) s.line[0] = -1;
    s.result = w == 3 ? 0 : w;
    if(w == MP_PLAYER) s.wins++;
    else if(w == 3) s.draws++;
    s.phase = MP_RESULT;
    if(w == MP_CPU) s.over = true;
    return true;
}

static void morpion_start(void)
{
    memset(&s, 0, sizeof s);
    new_round();
}

static void morpion_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    if(s.phase == MP_RESULT) {
        if(!repeat && (key == PLUS_KEY_OK || key == PLUS_KEY_EXE)) new_round();
        return;
    }
    if(s.phase != MP_PLAYING) return;
    int x = s.cursor % 3, y = s.cursor / 3;
    switch(key) {
    case PLUS_KEY_LEFT: if(x > 0) s.cursor--; break;
    case PLUS_KEY_RIGHT: if(x < 2) s.cursor++; break;
    case PLUS_KEY_UP: if(y > 0) s.cursor -= 3; break;
    case PLUS_KEY_DOWN: if(y < 2) s.cursor += 3; break;
    /* Pavé numérique : 7 8 9 / 4 5 6 / 1 2 3, comme sur la calculatrice. */
    case PLUS_KEY_7: s.cursor = 0; break;
    case PLUS_KEY_8: s.cursor = 1; break;
    case PLUS_KEY_9: s.cursor = 2; break;
    case PLUS_KEY_4: s.cursor = 3; break;
    case PLUS_KEY_5: s.cursor = 4; break;
    case PLUS_KEY_6: s.cursor = 5; break;
    case PLUS_KEY_1: s.cursor = 6; break;
    case PLUS_KEY_2: s.cursor = 7; break;
    case PLUS_KEY_3: s.cursor = 8; break;
    case PLUS_KEY_OK: case PLUS_KEY_EXE:
        if(repeat || s.cell[s.cursor]) break;
        s.cell[s.cursor] = MP_PLAYER;
        if(!check_end()) {
            s.phase = MP_CPU_WAIT;
            s.cpu_at = s.now_ms + CPU_DELAY;
        }
        break;
    default:
        break;
    }
}

static bool morpion_step(uint32_t now)
{
    s.now_ms = now;
    if(s.phase != MP_CPU_WAIT || (int32_t)(now - s.cpu_at) < 0) return false;
    int m = morpion_cpu_move(s.cell, true);
    if(m >= 0) s.cell[m] = MP_CPU;
    if(!check_end()) s.phase = MP_PLAYING;
    return true;
}

static int32_t morpion_score(void) { return s.wins * 3 + s.draws; }
static bool morpion_over(void) { return s.over; }

static plus_color_t const col_x = PLUS_RGB(60, 130, 240), col_o = PLUS_RGB(240, 90, 100);

static void draw_x(int cx, int cy, int r, plus_color_t c)
{
    for(int d = -2; d <= 2; d++) {
        plus_gfx_line(cx - r + d, cy - r, cx + r + d, cy + r, c);
        plus_gfx_line(cx - r + d, cy + r, cx + r + d, cy - r, c);
    }
}

static void draw_o(int cx, int cy, int r, plus_color_t c)
{
    plus_gfx_fill_circle(cx, cy, r, c);
    plus_gfx_fill_circle(cx, cy, r - 5, PLUS_WHITE);
}

static void morpion_draw(void)
{
    plus_color_t ink = PLUS_RGB(40, 50, 70), muted = PLUS_RGB(120, 130, 150);
    plus_gfx_clear(PLUS_RGB(244, 246, 252));
    game_hud(PLUS_TR("Morpion", "Tic-tac-toe"), morpion_score());

    plus_gfx_fill_rect(BX - 4, BY - 4, 3 * CELL + 8, 3 * CELL + 8, PLUS_WHITE);
    for(int i = 1; i < 3; i++) {
        plus_gfx_fill_rect(BX + i * CELL - 2, BY, 4, 3 * CELL, PLUS_RGB(200, 208, 222));
        plus_gfx_fill_rect(BX, BY + i * CELL - 2, 3 * CELL, 4, PLUS_RGB(200, 208, 222));
    }
    bool win_cell[9] = { false };
    if(s.line[0] >= 0 && s.phase == MP_RESULT)
        for(int i = 0; i < 3; i++) win_cell[s.line[i]] = true;

    for(int i = 0; i < 9; i++) {
        int cx = BX + (i % 3) * CELL + CELL / 2, cy = BY + (i / 3) * CELL + CELL / 2;
        if(win_cell[i])
            plus_gfx_fill_rect(cx - CELL / 2 + 3, cy - CELL / 2 + 3, CELL - 6, CELL - 6,
                PLUS_RGB(255, 236, 160));
        if(s.cell[i] == MP_PLAYER) draw_x(cx, cy, 16, col_x);
        else if(s.cell[i] == MP_CPU) draw_o(cx, cy, 18, col_o);
    }
    if(s.phase == MP_PLAYING) {
        int x = BX + (s.cursor % 3) * CELL, y = BY + (s.cursor / 3) * CELL;
        plus_gfx_rect(x + 3, y + 3, CELL - 6, CELL - 6, PLUS_RGB(255, 190, 40));
        plus_gfx_rect(x + 4, y + 4, CELL - 8, CELL - 8, PLUS_RGB(255, 190, 40));
    }

    int px = BX + 3 * CELL + 30;
    plus_textf(px, BY, ink, PLUS_TR("Manche %d", "Round %d"), s.round);
    plus_textf(px, BY + 16, muted, PLUS_TR("Victoires : %d", "Wins: %d"), s.wins);
    plus_textf(px, BY + 30, muted, PLUS_TR("Nuls : %d", "Draws: %d"), s.draws);
    draw_x(px + 8, BY + 62, 7, col_x);
    plus_text(px + 22, BY + 58, ink, PLUS_TR("toi", "you"));
    draw_o(px + 8, BY + 82, 8, col_o);
    plus_text(px + 22, BY + 78, ink, PLUS_TR("ordinateur", "computer"));

    char const *msg = NULL;
    if(s.phase == MP_CPU_WAIT) msg = PLUS_TR("L'ordinateur réfléchit...", "Computer is thinking...");
    else if(s.phase == MP_PLAYING) msg = PLUS_TR("À toi : flèches puis OK", "Your turn: arrows then OK");
    else if(s.result == MP_PLAYER) msg = PLUS_TR("Gagné ! OK : manche suivante", "You win! OK: next round");
    else if(s.result == 0) msg = PLUS_TR("Match nul. OK : manche suivante", "Draw. OK: next round");
    if(msg) plus_ui_text_wrap(px, BY + 110, PLUS_SAFE_X + PLUS_SAFE_W - px - 4, ink, msg);
}

plus_game_t const game_morpion = {
    .save_id = "MORPION",
    .name_fr = "Morpion", .name_en = "Tic-tac-toe",
    .help_fr = "Aligne trois croix avant l'ordinateur. Flèches ou pavé "
               "numérique, puis OK. Victoire +3, nul +1 ; la série s'arrête à "
               "la première défaite.",
    .help_en = "Line up three crosses before the computer. Arrows or keypad, "
               "then OK. Win +3, draw +1; the series ends at the first loss.",
    .start = morpion_start, .key = morpion_key, .step = morpion_step,
    .draw = morpion_draw, .score = morpion_score, .over = morpion_over,
};
