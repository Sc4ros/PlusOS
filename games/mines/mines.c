// Démineur (PlusOS) : ouvre toutes les cases sans mine.
// Flèches : curseur. OK : ouvrir. EXE : poser ou enlever un drapeau.
// La première case ouverte n'est jamais une mine.
#include "mines.h"
#include <stdio.h>
#include <string.h>

#define CELL 20
#define OX ((PLUS_W - MINES_W * CELL) / 2)
#define OY (PLUS_UI_BAR_H + 4)

static struct mines_state s;

struct mines_state *mines_state(void) { return &s; }

void mines_count_all(void)
{
    for(int y = 0; y < MINES_H; y++) {
        for(int x = 0; x < MINES_W; x++) {
            int n = 0;
            for(int dy = -1; dy <= 1; dy++)
                for(int dx = -1; dx <= 1; dx++) {
                    int nx = x + dx, ny = y + dy;
                    if((dx || dy) && nx >= 0 && ny >= 0 && nx < MINES_W &&
                       ny < MINES_H && s.mine[ny][nx]) n++;
                }
            s.near[y][x] = (uint8_t)n;
        }
    }
}

void mines_place(int fx, int fy)
{
    memset(s.mine, 0, sizeof s.mine);
    int placed = 0;
    while(placed < MINES_COUNT) {
        int x = (int)plus_rand_range(MINES_W), y = (int)plus_rand_range(MINES_H);
        int ax = x - fx, ay = y - fy;
        if(s.mine[y][x] || (ax >= -1 && ax <= 1 && ay >= -1 && ay <= 1)) continue;
        s.mine[y][x] = true;
        placed++;
    }
    mines_count_all();
    s.placed = true;
    s.start_ms = s.now_ms;
}

void mines_reveal(int x, int y)
{
    if(s.over || s.flag[y][x] || s.open[y][x]) return;
    if(!s.placed) mines_place(x, y);
    if(s.mine[y][x]) {
        s.open[y][x] = true;
        s.over = true;
        return;
    }

    /* Remplissage : une zone sans mine voisine s'ouvre d'un coup. */
    static int16_t stack[MINES_W * MINES_H];
    int top = 0;
    stack[top++] = (int16_t)(y * MINES_W + x);
    s.open[y][x] = true;
    s.opened++;
    while(top > 0) {
        int i = stack[--top], cx = i % MINES_W, cy = i / MINES_W;
        if(s.near[cy][cx]) continue;
        for(int dy = -1; dy <= 1; dy++) {
            for(int dx = -1; dx <= 1; dx++) {
                int nx = cx + dx, ny = cy + dy;
                if(nx < 0 || ny < 0 || nx >= MINES_W || ny >= MINES_H) continue;
                if(s.open[ny][nx] || s.flag[ny][nx] || s.mine[ny][nx]) continue;
                s.open[ny][nx] = true;
                s.opened++;
                stack[top++] = (int16_t)(ny * MINES_W + nx);
            }
        }
    }
    if(s.opened == MINES_W * MINES_H - MINES_COUNT) {
        s.over = true;
        s.won = true;
    }
}

static void mines_start(void)
{
    memset(&s, 0, sizeof s);
    s.cx = MINES_W / 2;
    s.cy = MINES_H / 2;
}

static void mines_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    switch(key) {
    case PLUS_KEY_LEFT: if(s.cx > 0) s.cx--; break;
    case PLUS_KEY_RIGHT: if(s.cx < MINES_W - 1) s.cx++; break;
    case PLUS_KEY_UP: if(s.cy > 0) s.cy--; break;
    case PLUS_KEY_DOWN: if(s.cy < MINES_H - 1) s.cy++; break;
    case PLUS_KEY_OK:
        if(!repeat) mines_reveal(s.cx, s.cy);
        break;
    case PLUS_KEY_EXE:
        if(repeat || s.open[s.cy][s.cx]) break;
        s.flag[s.cy][s.cx] = !s.flag[s.cy][s.cx];
        s.flags += s.flag[s.cy][s.cx] ? 1 : -1;
        break;
    default:
        break;
    }
}

static int seconds(void)
{
    return s.placed ? (int)((s.now_ms - s.start_ms) / 1000) : 0;
}

static bool mines_step(uint32_t now)
{
    int before = seconds();
    if(!s.over) s.now_ms = now;
    return seconds() != before;   /* le chrono change chaque seconde */
}

static int32_t mines_score(void)
{
    if(s.won) {
        int bonus = 999 - seconds();
        return 1000 + (bonus > 0 ? bonus : 0);
    }
    return s.opened;
}

static plus_color_t const number_colors[9] = {
    0, PLUS_RGB(60, 110, 230), PLUS_RGB(40, 150, 80), PLUS_RGB(220, 60, 70),
    PLUS_RGB(140, 70, 210), PLUS_RGB(210, 120, 30), PLUS_RGB(30, 150, 170),
    PLUS_RGB(50, 50, 60), PLUS_RGB(130, 130, 140),
};

static void draw_mine(int x, int y)
{
    int cx = x + CELL / 2, cy = y + CELL / 2;
    plus_color_t k = PLUS_RGB(30, 30, 40);
    plus_gfx_hline(cx - 7, cx + 7, cy, k);
    plus_gfx_vline(cx, cy - 7, cy + 7, k);
    plus_gfx_line(cx - 5, cy - 5, cx + 5, cy + 5, k);
    plus_gfx_line(cx - 5, cy + 5, cx + 5, cy - 5, k);
    plus_gfx_fill_circle(cx, cy, 5, k);
    plus_gfx_fill_rect(cx - 2, cy - 2, 2, 2, PLUS_WHITE);
}

static void draw_flag(int x, int y)
{
    int px = x + 7, py = y + 4;
    plus_gfx_vline(px, py, py + 12, PLUS_RGB(40, 40, 50));
    for(int i = 0; i < 6; i++)
        plus_gfx_hline(px + 1, px + 1 + (i < 3 ? i * 2 : (5 - i) * 2) + 1, py + i,
            PLUS_RGB(230, 60, 70));
    plus_gfx_hline(px - 3, px + 3, py + 12, PLUS_RGB(40, 40, 50));
}

static void mines_draw(void)
{
    plus_color_t closed = PLUS_RGB(110, 150, 210), light = PLUS_RGB(160, 195, 240);
    plus_color_t shade = PLUS_RGB(70, 100, 160), opened = PLUS_RGB(232, 238, 246);
    plus_color_t line = PLUS_RGB(205, 214, 228);

    plus_gfx_clear(PLUS_RGB(36, 52, 86));
    char right[40];
    int left = MINES_COUNT - s.flags;
    snprintf(right, sizeof right, "%s %d   %d:%02d", PLUS_TR("Mines", "Mines"), left,
        seconds() / 60, seconds() % 60);
    plus_ui_bar(PLUS_TR("Démineur", "Minesweeper"), right);

    for(int y = 0; y < MINES_H; y++) {
        for(int x = 0; x < MINES_W; x++) {
            int px = OX + x * CELL, py = OY + y * CELL;
            bool show_mine = s.over && s.mine[y][x];
            if(s.open[y][x] || show_mine) {
                bool boom = s.open[y][x] && s.mine[y][x];
                plus_gfx_fill_rect(px, py, CELL, CELL,
                    boom ? PLUS_RGB(240, 110, 110) : opened);
                plus_gfx_rect(px, py, CELL, CELL, line);
                if(s.mine[y][x]) draw_mine(px, py);
                else if(s.near[y][x]) {
                    char n[2] = { (char)('0' + s.near[y][x]), 0 };
                    struct plus_text_style st = { number_colors[s.near[y][x]], PLUS_NONE,
                        PLUS_ALIGN_CENTER, 2 };
                    plus_text_ex(px + CELL / 2 + 1, py + 2, &st, n);
                }
            }
            else {
                plus_gfx_fill_rect(px, py, CELL, CELL, closed);
                plus_gfx_hline(px, px + CELL - 1, py, light);
                plus_gfx_vline(px, py, py + CELL - 1, light);
                plus_gfx_hline(px, px + CELL - 1, py + CELL - 1, shade);
                plus_gfx_vline(px + CELL - 1, py, py + CELL - 1, shade);
                if(s.flag[y][x]) draw_flag(px, py);
            }
            /* Drapeau faux, montré à la fin */
            if(s.over && s.flag[y][x] && !s.mine[y][x])
                plus_gfx_line(px + 3, py + 3, px + CELL - 4, py + CELL - 4, PLUS_RGB(220, 40, 40));
        }
    }

    /* Curseur bien visible : double cadre jaune */
    int px = OX + s.cx * CELL, py = OY + s.cy * CELL;
    plus_gfx_rect(px - 1, py - 1, CELL + 2, CELL + 2, PLUS_RGB(255, 210, 60));
    plus_gfx_rect(px, py, CELL, CELL, PLUS_RGB(255, 210, 60));

    struct plus_text_style st = { PLUS_RGB(170, 185, 215), PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(PLUS_W / 2, OY + MINES_H * CELL + 6, &st,
        PLUS_TR("Flèches : bouger   OK : ouvrir   EXE : drapeau",
                "Arrows: move   OK: open   EXE: flag"));
}

static bool mines_over(void) { return s.over; }
static bool mines_won(void) { return s.won; }

plus_game_t const game_mines = {
    .save_id = "MINES",
    .name_fr = "Démineur", .name_en = "Minesweeper",
    .help_fr = "Ouvre toutes les cases sans mine. Un nombre indique combien de "
               "mines touchent la case. OK ouvre, EXE pose un drapeau.",
    .help_en = "Open every cell without a mine. A number tells how many mines "
               "touch the cell. OK opens, EXE places a flag.",
    .start = mines_start, .key = mines_key, .step = mines_step,
    .draw = mines_draw, .score = mines_score, .over = mines_over, .won = mines_won,
};
