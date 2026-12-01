// Sudoku (PlusOS) : remplis la grille, chaque chiffre une fois par ligne,
// colonne et bloc. Grilles générées à solution unique.
// Flèches : case. 1 à 9 : écrire. DEL ou 0 : effacer.
#include "sudoku.h"
#include <stdio.h>
#include <string.h>

#define CELL 21
#define BX (PLUS_SAFE_X + 30)
#define BY (PLUS_UI_BAR_H + 4)

static struct sudoku_state s;

struct sudoku_state *sudoku_state(void) { return &s; }

static int box_of(int i) { return (i / 27) * 3 + (i % 9) / 3; }

bool sudoku_conflict(uint8_t const g[81], int i)
{
    if(!g[i]) return false;
    int r = i / 9, c = i % 9, b = box_of(i);
    for(int j = 0; j < 81; j++) {
        if(j == i || g[j] != g[i]) continue;
        if(j / 9 == r || j % 9 == c || box_of(j) == b) return true;
    }
    return false;
}

/* --- Solveur par masques de bits : 1 bit par chiffre --- */

struct solver {
    uint8_t g[81];
    uint16_t row[9], col[9], box[9];
};

static void solver_init(struct solver *v, uint8_t const g[81])
{
    memset(v, 0, sizeof *v);
    memcpy(v->g, g, 81);
    for(int i = 0; i < 81; i++) {
        if(!g[i]) continue;
        uint16_t bit = (uint16_t)(1 << g[i]);
        v->row[i / 9] |= bit;
        v->col[i % 9] |= bit;
        v->box[box_of(i)] |= bit;
    }
}

static int popcount(uint16_t m)
{
    int n = 0;
    while(m) { m &= (uint16_t)(m - 1); n++; }
    return n;
}

/* Compte les solutions (jusqu'à limit). Si shuffle, essaie les chiffres
   dans un ordre aléatoire et s'arrête sur la première : sert à créer une
   grille pleine. */
static int search(struct solver *v, int limit, bool shuffle)
{
    /* Case vide avec le moins de possibilités. */
    int best = -1, best_n = 10;
    uint16_t best_mask = 0;
    for(int i = 0; i < 81; i++) {
        if(v->g[i]) continue;
        uint16_t used = v->row[i / 9] | v->col[i % 9] | v->box[box_of(i)];
        uint16_t free_mask = (uint16_t)(~used & 0x3fe);
        int n = popcount(free_mask);
        if(n < best_n) { best = i; best_n = n; best_mask = free_mask; }
        if(n == 0) return 0;
    }
    if(best < 0) return 1;   /* grille pleine */

    int digits[9], nd = 0;
    for(int d = 1; d <= 9; d++) if(best_mask & (1 << d)) digits[nd++] = d;
    if(shuffle)
        for(int k = nd - 1; k > 0; k--) {
            int j = (int)plus_rand_range((uint32_t)k + 1);
            int t = digits[k]; digits[k] = digits[j]; digits[j] = t;
        }

    int count = 0, r = best / 9, c = best % 9, b = box_of(best);
    for(int k = 0; k < nd && count < limit; k++) {
        uint16_t bit = (uint16_t)(1 << digits[k]);
        v->g[best] = (uint8_t)digits[k];
        v->row[r] |= bit; v->col[c] |= bit; v->box[b] |= bit;
        count += search(v, limit - count, shuffle);
        if(shuffle && count) return count;   /* garde la grille trouvée */
        v->row[r] &= (uint16_t)~bit; v->col[c] &= (uint16_t)~bit; v->box[b] &= (uint16_t)~bit;
        v->g[best] = 0;
    }
    return count;
}

int sudoku_count_solutions(uint8_t const grid[81], int limit)
{
    static struct solver v;
    solver_init(&v, grid);
    return search(&v, limit, false);
}

void sudoku_generate(int givens)
{
    static struct solver v;
    uint8_t empty[81] = { 0 };
    solver_init(&v, empty);
    search(&v, 1, true);
    memcpy(s.solution, v.g, 81);
    memcpy(s.grid, v.g, 81);

    /* Retire des chiffres au hasard tant que la solution reste unique. */
    int order[81];
    for(int i = 0; i < 81; i++) order[i] = i;
    for(int k = 80; k > 0; k--) {
        int j = (int)plus_rand_range((uint32_t)k + 1);
        int t = order[k]; order[k] = order[j]; order[j] = t;
    }
    int left = 81;
    for(int k = 0; k < 81 && left > givens; k++) {
        int i = order[k];
        uint8_t keep = s.grid[i];
        s.grid[i] = 0;
        if(sudoku_count_solutions(s.grid, 2) != 1) s.grid[i] = keep;
        else left--;
    }
    for(int i = 0; i < 81; i++) s.given[i] = s.grid[i] != 0;
}

static void sudoku_start(void)
{
    memset(&s, 0, sizeof s);
    sudoku_generate(SUDOKU_GIVENS);
    s.cursor = 40;
}

static void check_win(void)
{
    for(int i = 0; i < 81; i++)
        if(!s.grid[i] || sudoku_conflict(s.grid, i)) return;
    s.won = s.over = true;
}

static void sudoku_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    int r = s.cursor / 9, c = s.cursor % 9;
    switch(key) {
    case PLUS_KEY_LEFT: c = (c + 8) % 9; break;
    case PLUS_KEY_RIGHT: c = (c + 1) % 9; break;
    case PLUS_KEY_UP: r = (r + 8) % 9; break;
    case PLUS_KEY_DOWN: r = (r + 1) % 9; break;
    default:
        if(repeat || s.given[s.cursor]) return;
        if(key >= PLUS_KEY_1 && key <= PLUS_KEY_9)
            s.grid[s.cursor] = (uint8_t)(key - PLUS_KEY_1 + 1);
        else if(key == PLUS_KEY_DEL || key == PLUS_KEY_0)
            s.grid[s.cursor] = 0;
        else return;
        check_win();
        return;
    }
    s.cursor = r * 9 + c;
}

static int seconds(void) { return (int)((s.now_ms - s.start_ms) / 1000); }

static bool sudoku_step(uint32_t now)
{
    int before = seconds();
    if(!s.over) s.now_ms = now;
    return seconds() != before;
}

static void sudoku_draw(void)
{
    plus_color_t bg = PLUS_RGB(246, 244, 238), paper = PLUS_WHITE;
    plus_color_t thin = PLUS_RGB(200, 200, 210), thick = PLUS_RGB(50, 60, 90);
    plus_color_t given = PLUS_RGB(30, 36, 60), mine = PLUS_RGB(50, 110, 230);
    plus_color_t bad = PLUS_RGB(220, 50, 60), same = PLUS_RGB(220, 232, 252);
    plus_color_t zone = PLUS_RGB(240, 244, 250), sel = PLUS_RGB(255, 222, 120);

    plus_gfx_clear(bg);
    char right[24];
    snprintf(right, sizeof right, "%d:%02d", seconds() / 60, seconds() % 60);
    plus_ui_bar("Sudoku", right);

    int cr = s.cursor / 9, cc = s.cursor % 9, cb = box_of(s.cursor);
    uint8_t cv = s.grid[s.cursor];
    plus_gfx_fill_rect(BX, BY, 9 * CELL, 9 * CELL, paper);
    for(int i = 0; i < 81; i++) {
        int x = BX + (i % 9) * CELL, y = BY + (i / 9) * CELL;
        plus_color_t fill = paper;
        if(i / 9 == cr || i % 9 == cc || box_of(i) == cb) fill = zone;
        if(cv && s.grid[i] == cv) fill = same;
        if(i == s.cursor) fill = sel;
        plus_gfx_fill_rect(x, y, CELL, CELL, fill);
        if(s.grid[i]) {
            char d[2] = { (char)('0' + s.grid[i]), 0 };
            plus_color_t fg = s.given[i] ? given : mine;
            if(!s.given[i] && sudoku_conflict(s.grid, i)) fg = bad;
            struct plus_text_style st = { fg, PLUS_NONE, PLUS_ALIGN_CENTER, 2 };
            plus_text_ex(x + CELL / 2 + 1, y + 2, &st, d);
        }
    }
    for(int k = 0; k <= 9; k++) {
        plus_color_t c = (k % 3 == 0) ? thick : thin;
        plus_gfx_vline(BX + k * CELL, BY, BY + 9 * CELL, c);
        plus_gfx_hline(BX, BX + 9 * CELL, BY + k * CELL, c);
        if(k % 3 == 0) {
            plus_gfx_vline(BX + k * CELL + 1, BY, BY + 9 * CELL, c);
            plus_gfx_hline(BX, BX + 9 * CELL, BY + k * CELL + 1, c);
        }
    }

    /* Panneau : chiffres restants à placer */
    int px = BX + 9 * CELL + 24;
    plus_text(px, BY + 2, thick, PLUS_TR("Restants", "Left"));
    for(int d = 1; d <= 9; d++) {
        int n = 9;
        for(int i = 0; i < 81; i++) if(s.grid[i] == d) n--;
        int x = px + ((d - 1) % 3) * 40, y = BY + 18 + ((d - 1) / 3) * 26;
        plus_gfx_fill_rect(x, y, 34, 22, n <= 0 ? PLUS_RGB(220, 240, 225) : paper);
        plus_gfx_rect(x, y, 34, 22, thin);
        plus_textf(x + 4, y + 7, n <= 0 ? PLUS_RGB(60, 150, 90) : given, "%d", d);
        plus_textf(x + 18, y + 7, PLUS_RGB(140, 145, 160), "%d", n < 0 ? 0 : n);
    }
    plus_ui_text_wrap(px, BY + 104, PLUS_SAFE_X + PLUS_SAFE_W - px - 2,
        PLUS_RGB(110, 115, 130),
        PLUS_TR("1 à 9 : écrire\nDEL ou 0 : effacer\nEn rouge : chiffre en double",
                "1 to 9: write\nDEL or 0: erase\nRed: duplicate digit"));
}

static int32_t sudoku_score(void)
{
    if(!s.won) return 0;
    int bonus = 1800 - seconds();
    return 1000 + (bonus > 0 ? bonus : 0);
}

static bool sudoku_over(void) { return s.over; }
static bool sudoku_won(void) { return s.won; }

plus_game_t const game_sudoku = {
    .save_id = "SUDOKU",
    .name_fr = "Sudoku", .name_en = "Sudoku",
    .help_fr = "Remplis la grille : chaque chiffre de 1 à 9 une seule fois par "
               "ligne, colonne et bloc. Chaque grille a une seule solution. "
               "Plus tu es rapide, plus le score est haut.",
    .help_en = "Fill the grid: each digit 1 to 9 once per row, column and box. "
               "Every grid has a single solution. The faster, the higher the "
               "score.",
    .start = sudoku_start, .key = sudoku_key, .step = sudoku_step,
    .draw = sudoku_draw, .score = sudoku_score, .over = sudoku_over, .won = sudoku_won,
};
