// Aligne 4 (PlusOS) : aligne quatre pions avant l'ordinateur, en les
// laissant tomber dans les colonnes. Jeu original dans le genre « quatre
// en ligne ».
// ← → : colonne. OK ou EXE : lâcher. Touches 1 à 7 : colonne directe.
// Une série de manches : victoire +3, nul +1 ; arrêt à la première défaite.
#include "aligne4.h"
#include <string.h>

#define CELL 26
#define BX (PLUS_SAFE_X + 24)
#define BY (PLUS_UI_BAR_H + 30)
#define CPU_DELAY 300
#define CPU_DEPTH 4

static struct aligne4_state s;

struct aligne4_state *aligne4_state(void) { return &s; }

int aligne4_drop_row(uint8_t const c[A4_ROWS][A4_COLS], int col)
{
    if(col < 0 || col >= A4_COLS) return -1;
    for(int r = A4_ROWS - 1; r >= 0; r--)
        if(!c[r][col]) return r;
    return -1;
}

int aligne4_winner(uint8_t const c[A4_ROWS][A4_COLS], int win[4][2])
{
    static int const dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    for(int r = 0; r < A4_ROWS; r++) {
        for(int col = 0; col < A4_COLS; col++) {
            uint8_t who = c[r][col];
            if(!who) continue;
            for(int d = 0; d < 4; d++) {
                int k = 1;
                while(k < 4) {
                    int rr = r + dirs[d][0] * k, cc = col + dirs[d][1] * k;
                    if(rr < 0 || rr >= A4_ROWS || cc < 0 || cc >= A4_COLS ||
                       c[rr][cc] != who) break;
                    k++;
                }
                if(k == 4) {
                    if(win)
                        for(int i = 0; i < 4; i++) {
                            win[i][0] = r + dirs[d][0] * i;
                            win[i][1] = col + dirs[d][1] * i;
                        }
                    return who;
                }
            }
        }
    }
    for(int col = 0; col < A4_COLS; col++) if(!c[0][col]) return 0;
    return 3;
}

/* Note d'une position pour l'ordinateur : fenêtres de 4 cases encore
   jouables, et colonne du milieu. */
static int evaluate(uint8_t c[A4_ROWS][A4_COLS])
{
    static int const dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
    int score = 0;
    for(int r = 0; r < A4_ROWS; r++)
        if(c[r][A4_COLS / 2] == A4_CPU) score += 3;
        else if(c[r][A4_COLS / 2] == A4_PLAYER) score -= 3;
    for(int r = 0; r < A4_ROWS; r++) {
        for(int col = 0; col < A4_COLS; col++) {
            for(int d = 0; d < 4; d++) {
                int er = r + dirs[d][0] * 3, ec = col + dirs[d][1] * 3;
                if(er < 0 || er >= A4_ROWS || ec < 0 || ec >= A4_COLS) continue;
                int mine = 0, theirs = 0;
                for(int k = 0; k < 4; k++) {
                    uint8_t v = c[r + dirs[d][0] * k][col + dirs[d][1] * k];
                    if(v == A4_CPU) mine++;
                    else if(v == A4_PLAYER) theirs++;
                }
                if(mine && theirs) continue;
                static int const w[4] = { 0, 1, 5, 40 };
                if(mine) score += w[mine];
                if(theirs) score -= w[theirs] + (theirs == 3 ? 20 : 0);
            }
        }
    }
    return score;
}

/* Ordre de recherche : le milieu d'abord (élague mieux). */
static int const order[A4_COLS] = { 3, 2, 4, 1, 5, 0, 6 };

static int negamax(uint8_t c[A4_ROWS][A4_COLS], int depth, int alpha, int beta, int who)
{
    int w = aligne4_winner(c, NULL);
    int sign = who == A4_CPU ? 1 : -1;
    if(w == A4_CPU) return sign * (100000 + depth);
    if(w == A4_PLAYER) return -sign * (100000 + depth);
    if(w == 3) return 0;
    if(depth == 0) return sign * evaluate(c);

    int best = -1000000;
    for(int i = 0; i < A4_COLS; i++) {
        int col = order[i], r = aligne4_drop_row(c, col);
        if(r < 0) continue;
        c[r][col] = (uint8_t)who;
        int v = -negamax(c, depth - 1, -beta, -alpha, who == A4_CPU ? A4_PLAYER : A4_CPU);
        c[r][col] = A4_EMPTY;
        if(v > best) best = v;
        if(v > alpha) alpha = v;
        if(alpha >= beta) break;
    }
    return best;
}

int aligne4_cpu_move(uint8_t const cell[A4_ROWS][A4_COLS], int depth)
{
    uint8_t c[A4_ROWS][A4_COLS];
    memcpy(c, cell, sizeof c);
    int best = -2000000, best_col = -1;
    for(int i = 0; i < A4_COLS; i++) {
        int col = order[i], r = aligne4_drop_row(c, col);
        if(r < 0) continue;
        c[r][col] = A4_CPU;
        int v = -negamax(c, depth - 1, -1000000, 1000000, A4_PLAYER);
        c[r][col] = A4_EMPTY;
        if(v > best) { best = v; best_col = col; }
    }
    return best_col;
}

static void new_round(void)
{
    memset(s.cell, 0, sizeof s.cell);
    s.cursor = A4_COLS / 2;
    s.round++;
    s.result = 0;
    s.has_win = false;
    if(s.round % 2 == 0) {
        s.phase = A4_CPU_WAIT;
        s.cpu_at = s.now_ms + CPU_DELAY;
    }
    else {
        s.phase = A4_PLAYING;
    }
}

static void aligne4_start(void)
{
    memset(&s, 0, sizeof s);
    new_round();
}

static void drop(int col, int who)
{
    int r = aligne4_drop_row(s.cell, col);
    if(r < 0) return;
    s.fall_col = col;
    s.fall_row = r;
    s.fall_who = who;
    s.fall_start = s.now_ms;
    s.phase = A4_FALLING;
}

static uint32_t fall_ms(void)
{
    return 80 + (uint32_t)s.fall_row * 35;
}

/* Le pion a fini de tomber : on le pose et on regarde la suite. */
static void land(void)
{
    s.cell[s.fall_row][s.fall_col] = (uint8_t)s.fall_who;
    int w = aligne4_winner(s.cell, s.win);
    if(w) {
        s.has_win = (w == 1 || w == 2);
        s.result = w == 3 ? 0 : w;
        if(w == A4_PLAYER) s.wins++;
        else if(w == 3) s.draws++;
        s.phase = A4_RESULT;
        if(w == A4_CPU) s.over = true;
        return;
    }
    if(s.fall_who == A4_PLAYER) {
        s.phase = A4_CPU_WAIT;
        s.cpu_at = s.now_ms + CPU_DELAY;
    }
    else {
        s.phase = A4_PLAYING;
    }
}

static void aligne4_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    if(s.phase == A4_RESULT) {
        if(!repeat && (key == PLUS_KEY_OK || key == PLUS_KEY_EXE)) new_round();
        return;
    }
    if(s.phase != A4_PLAYING) return;
    if(key >= PLUS_KEY_1 && key <= PLUS_KEY_7) {
        s.cursor = (int)(key - PLUS_KEY_1);
        if(!repeat) drop(s.cursor, A4_PLAYER);
        return;
    }
    switch(key) {
    case PLUS_KEY_LEFT: if(s.cursor > 0) s.cursor--; break;
    case PLUS_KEY_RIGHT: if(s.cursor < A4_COLS - 1) s.cursor++; break;
    case PLUS_KEY_OK: case PLUS_KEY_EXE: case PLUS_KEY_DOWN:
        if(!repeat) drop(s.cursor, A4_PLAYER);
        break;
    default:
        break;
    }
}

static bool aligne4_step(uint32_t now)
{
    s.now_ms = now;
    if(s.phase == A4_FALLING) {
        if(now - s.fall_start >= fall_ms()) land();
        return true;   /* animation */
    }
    if(s.phase == A4_CPU_WAIT && (int32_t)(now - s.cpu_at) >= 0) {
        int col = aligne4_cpu_move(s.cell, CPU_DEPTH);
        if(col >= 0) drop(col, A4_CPU);
        return true;
    }
    return false;
}

static int32_t aligne4_score(void) { return s.wins * 3 + s.draws; }
static bool aligne4_over(void) { return s.over; }

static plus_color_t const col_player = PLUS_RGB(240, 90, 90);
static plus_color_t const col_cpu = PLUS_RGB(250, 196, 60);

static void draw_piece(int cx, int cy, int who)
{
    plus_color_t c = who == A4_PLAYER ? col_player : col_cpu;
    plus_gfx_fill_circle(cx, cy, CELL / 2 - 3, c);
    plus_gfx_circle(cx, cy, CELL / 2 - 7, PLUS_RGB(255, 255, 255));
}

static void aligne4_draw(void)
{
    plus_color_t ink = PLUS_RGB(230, 236, 250), muted = PLUS_RGB(150, 165, 200);
    plus_color_t board = PLUS_RGB(40, 90, 190), hole = PLUS_RGB(16, 24, 48);
    plus_gfx_clear(PLUS_RGB(16, 24, 48));
    game_hud("Aligne 4", aligne4_score());

    /* Pion au-dessus de la colonne choisie */
    if(s.phase == A4_PLAYING)
        draw_piece(BX + s.cursor * CELL + CELL / 2, BY - CELL / 2 - 2, A4_PLAYER);

    /* Pion qui tombe (dessiné avant le plateau : il passe derrière). */
    if(s.phase == A4_FALLING) {
        uint32_t t = s.now_ms - s.fall_start, d = fall_ms();
        if(t > d) t = d;
        int y_from = BY - CELL / 2, y_to = BY + s.fall_row * CELL + CELL / 2;
        /* Chute accélérée : y = départ + (arrivée - départ) * (t/d)² */
        int y = y_from + (int)((int64_t)(y_to - y_from) * t * t / ((int64_t)d * d));
        draw_piece(BX + s.fall_col * CELL + CELL / 2, y, s.fall_who);
    }

    /* Plateau : rectangle percé de trous ronds */
    for(int r = 0; r < A4_ROWS; r++) {
        for(int col = 0; col < A4_COLS; col++) {
            int x = BX + col * CELL, y = BY + r * CELL;
            int cx = x + CELL / 2, cy = y + CELL / 2;
            plus_gfx_fill_rect(x, y, CELL, CELL, board);
            if(s.cell[r][col]) draw_piece(cx, cy, s.cell[r][col]);
            else if(!(s.phase == A4_FALLING && col == s.fall_col && r < s.fall_row))
                plus_gfx_fill_circle(cx, cy, CELL / 2 - 3, hole);
        }
    }
    /* Pendant la chute, les trous traversés laissent voir le pion. */
    if(s.phase == A4_FALLING) {
        uint32_t t = s.now_ms - s.fall_start, d = fall_ms();
        if(t > d) t = d;
        int y_from = BY - CELL / 2, y_to = BY + s.fall_row * CELL + CELL / 2;
        int y = y_from + (int)((int64_t)(y_to - y_from) * t * t / ((int64_t)d * d));
        for(int r = 0; r < s.fall_row; r++) {
            int cx = BX + s.fall_col * CELL + CELL / 2, cy = BY + r * CELL + CELL / 2;
            plus_gfx_fill_circle(cx, cy, CELL / 2 - 3, hole);
            if(y > cy - CELL && y < cy + CELL) {
                plus_gfx_clip(cx - CELL / 2 + 3, cy - CELL / 2 + 3, CELL - 5, CELL - 5);
                draw_piece(cx, y, s.fall_who);
                plus_gfx_clip_reset();
            }
        }
    }
    if(s.has_win && s.phase == A4_RESULT)
        for(int i = 0; i < 4; i++) {
            int cx = BX + s.win[i][1] * CELL + CELL / 2, cy = BY + s.win[i][0] * CELL + CELL / 2;
            plus_gfx_circle(cx, cy, CELL / 2 - 1, PLUS_WHITE);
            plus_gfx_circle(cx, cy, CELL / 2 - 2, PLUS_WHITE);
        }
    plus_gfx_fill_rect(BX - 4, BY + A4_ROWS * CELL, A4_COLS * CELL + 8, 4, board);

    int px = BX + A4_COLS * CELL + 24;
    plus_textf(px, BY - 18, ink, PLUS_TR("Manche %d", "Round %d"), s.round);
    plus_textf(px, BY - 2, muted, PLUS_TR("Victoires : %d", "Wins: %d"), s.wins);
    plus_textf(px, BY + 12, muted, PLUS_TR("Nuls : %d", "Draws: %d"), s.draws);
    draw_piece(px + 10, BY + 44, A4_PLAYER);
    plus_text(px + 26, BY + 40, ink, PLUS_TR("toi", "you"));
    draw_piece(px + 10, BY + 72, A4_CPU);
    plus_text(px + 26, BY + 68, ink, PLUS_TR("ordinateur", "computer"));

    char const *msg = NULL;
    if(s.phase == A4_CPU_WAIT) msg = PLUS_TR("L'ordinateur réfléchit...", "Computer is thinking...");
    else if(s.phase == A4_PLAYING) msg = PLUS_TR("← → puis OK, ou 1 à 7", "← → then OK, or 1 to 7");
    else if(s.phase == A4_RESULT && s.result == A4_PLAYER)
        msg = PLUS_TR("Gagné ! OK : manche suivante", "You win! OK: next round");
    else if(s.phase == A4_RESULT && s.result == 0)
        msg = PLUS_TR("Match nul. OK : manche suivante", "Draw. OK: next round");
    if(msg) plus_ui_text_wrap(px, BY + 100, PLUS_SAFE_X + PLUS_SAFE_W - px - 4, ink, msg);
}

plus_game_t const game_aligne4 = {
    .save_id = "ALIGNE4",
    .name_fr = "Aligne 4", .name_en = "Line 4",
    .help_fr = "Aligne quatre pions (ligne, colonne ou diagonale) avant "
               "l'ordinateur. ← → puis OK, ou les touches 1 à 7. Victoire +3, "
               "nul +1 ; la série s'arrête à la première défaite.",
    .help_en = "Line up four pieces (row, column or diagonal) before the "
               "computer. ← → then OK, or keys 1 to 7. Win +3, draw +1; the "
               "series ends at the first loss.",
    .start = aligne4_start, .key = aligne4_key, .step = aligne4_step,
    .draw = aligne4_draw, .score = aligne4_score, .over = aligne4_over,
};
