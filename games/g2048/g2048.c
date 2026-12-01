// 2048 (PlusOS) : fais glisser les tuiles, deux tuiles égales fusionnent.
// Flèches : glisser. La partie s'arrête quand plus aucun coup n'est possible.
#include "g2048.h"
#include <stdio.h>
#include <string.h>

#define N G2048_N
#define TILE 42
#define GAP 4
#define BOARD (N * TILE + (N + 1) * GAP)
#define BX (PLUS_SAFE_X + 24)
#define BY (PLUS_UI_BAR_H + 6)

/* Durée de l'apparition d'une nouvelle tuile (ms). */
#define POP_MS 120

static uint8_t grid[N][N];
static int32_t score;
static uint8_t best_tile;
static bool over;
static int pop_x = -1, pop_y = -1;
static uint32_t pop_start, now_ms;

uint8_t (*g2048_grid(void))[G2048_N] { return grid; }
void g2048_set_score(int32_t value) { score = value; }

static void spawn(void)
{
    int empty = 0;
    for(int y = 0; y < N; y++)
        for(int x = 0; x < N; x++)
            if(!grid[y][x]) empty++;
    if(!empty) return;
    int k = (int)plus_rand_range((uint32_t)empty);
    for(int y = 0; y < N; y++) {
        for(int x = 0; x < N; x++) {
            if(grid[y][x] || k-- > 0) continue;
            /* 90 % de 2, 10 % de 4 */
            grid[y][x] = plus_rand_range(10) == 0 ? 2 : 1;
            pop_x = x;
            pop_y = y;
            pop_start = now_ms;
            return;
        }
    }
}

/* Glisse une ligne de 4 cases vers l'indice 0. */
static bool slide_line(uint8_t *cell[N])
{
    uint8_t in[N], out[N] = { 0 };
    int n = 0;
    for(int i = 0; i < N; i++) {
        in[i] = *cell[i];
        if(in[i]) out[n++] = in[i];
    }
    /* Fusions : chaque tuile ne fusionne qu'une fois par coup. */
    uint8_t res[N] = { 0 };
    int m = 0;
    for(int i = 0; i < n; i++) {
        if(i + 1 < n && out[i] == out[i + 1]) {
            res[m] = (uint8_t)(out[i] + 1);
            score += 1L << res[m];
            if(res[m] > best_tile) best_tile = res[m];
            m++;
            i++;
        }
        else {
            res[m++] = out[i];
        }
    }
    bool moved = false;
    for(int i = 0; i < N; i++) {
        if(res[i] != in[i]) moved = true;
        *cell[i] = res[i];
    }
    return moved;
}

bool g2048_slide(int dir)
{
    bool moved = false;
    for(int a = 0; a < N; a++) {
        uint8_t *line[N];
        for(int b = 0; b < N; b++) {
            switch(dir) {
            case G2048_LEFT:  line[b] = &grid[a][b]; break;
            case G2048_RIGHT: line[b] = &grid[a][N - 1 - b]; break;
            case G2048_UP:    line[b] = &grid[b][a]; break;
            default:          line[b] = &grid[N - 1 - b][a]; break;
            }
        }
        if(slide_line(line)) moved = true;
    }
    return moved;
}

bool g2048_can_move(void)
{
    for(int y = 0; y < N; y++) {
        for(int x = 0; x < N; x++) {
            if(!grid[y][x]) return true;
            if(x + 1 < N && grid[y][x] == grid[y][x + 1]) return true;
            if(y + 1 < N && grid[y][x] == grid[y + 1][x]) return true;
        }
    }
    return false;
}

static void g2048_start(void)
{
    memset(grid, 0, sizeof grid);
    score = 0;
    best_tile = 0;
    over = false;
    now_ms = 0;
    spawn();
    spawn();
    pop_x = -1;
}

static void g2048_key(plus_key_t key, bool repeat)
{
    if(repeat || over) return;
    int dir;
    switch(key) {
    case PLUS_KEY_UP: dir = G2048_UP; break;
    case PLUS_KEY_DOWN: dir = G2048_DOWN; break;
    case PLUS_KEY_LEFT: dir = G2048_LEFT; break;
    case PLUS_KEY_RIGHT: dir = G2048_RIGHT; break;
    default: return;
    }
    if(g2048_slide(dir)) spawn();
    if(!g2048_can_move()) over = true;
}

static bool g2048_step(uint32_t now)
{
    now_ms = now;
    /* Redessine seulement pendant l'apparition d'une tuile. */
    return pop_x >= 0 && now - pop_start <= POP_MS + 40;
}

/* Palette propre à PlusOS : du bleu glacier au violet, puis à l'or. */
static plus_color_t tile_color(int e)
{
    static plus_color_t const colors[] = {
        PLUS_RGB(214, 222, 236),
        PLUS_RGB(236, 242, 255), PLUS_RGB(204, 222, 255), PLUS_RGB(140, 190, 255),
        PLUS_RGB(90, 160, 250), PLUS_RGB(60, 120, 230), PLUS_RGB(110, 90, 220),
        PLUS_RGB(160, 80, 210), PLUS_RGB(210, 70, 170), PLUS_RGB(240, 90, 120),
        PLUS_RGB(250, 140, 70), PLUS_RGB(240, 190, 40), PLUS_RGB(40, 190, 140),
    };
    int n = (int)(sizeof colors / sizeof *colors);
    return colors[e < n ? e : n - 1];
}

static void draw_tile(int x, int y, int e, int size)
{
    int off = (TILE - size) / 2;
    plus_gfx_fill_rect(x + off, y + off, size, size, tile_color(e));
    if(!e || size < TILE - 6) return;

    char buf[12];
    snprintf(buf, sizeof buf, "%ld", 1L << e);
    int len = (int)strlen(buf);
    plus_color_t fg = e <= 2 ? PLUS_RGB(40, 56, 90) : PLUS_WHITE;
    struct plus_text_style st = { fg, PLUS_NONE, PLUS_ALIGN_CENTER,
        (uint8_t)(len <= 3 ? 2 : 1) };
    int h = PLUS_FONT_H * st.scale;
    plus_text_ex(x + TILE / 2, y + (TILE - h) / 2 + 1, &st, buf);
}

static void g2048_draw(void)
{
    plus_gfx_clear(PLUS_RGB(240, 244, 250));
    game_hud("2048", score);

    plus_gfx_fill_rect(BX, BY, BOARD, BOARD, PLUS_RGB(160, 176, 204));
    for(int y = 0; y < N; y++) {
        for(int x = 0; x < N; x++) {
            int px = BX + GAP + x * (TILE + GAP), py = BY + GAP + y * (TILE + GAP);
            int size = TILE;
            if(x == pop_x && y == pop_y && now_ms - pop_start < POP_MS)
                size = TILE / 2 + (int)((now_ms - pop_start) * (TILE / 2) / POP_MS);
            draw_tile(px, py, 0, TILE);
            if(grid[y][x]) draw_tile(px, py, grid[y][x], size);
        }
    }

    /* Panneau de droite */
    int px = BX + BOARD + 24;
    plus_color_t dark = PLUS_RGB(40, 56, 90);
    struct plus_text_style big = { dark, PLUS_NONE, PLUS_ALIGN_LEFT, 3 };
    plus_text_ex(px, BY + 4, &big, "2048");
    plus_textf(px, BY + 44, dark, "%s : %ld", plus_tr(PLUS_STR_SCORE), (long)score);
    if(best_tile)
        plus_textf(px, BY + 58, dark, PLUS_TR("Plus grande : %ld", "Largest: %ld"),
            1L << best_tile);
    plus_ui_text_wrap(px, BY + 86, PLUS_SAFE_X + PLUS_SAFE_W - px - 4,
        PLUS_RGB(110, 122, 150),
        PLUS_TR("Flèches : glisser. Deux tuiles égales fusionnent. "
                "Vise 2048 !",
                "Arrows: slide. Two equal tiles merge. Aim for 2048!"));
}

static int32_t g2048_score(void) { return score; }
static bool g2048_over(void) { return over; }

plus_game_t const game_2048 = {
    .save_id = "G2048",
    .name_fr = "2048", .name_en = "2048",
    .help_fr = "Flèches : faire glisser toutes les tuiles. Deux tuiles égales "
               "fusionnent. Atteins 2048, puis continue !",
    .help_en = "Arrows: slide all tiles. Two equal tiles merge. Reach 2048, "
               "then keep going!",
    .start = g2048_start, .key = g2048_key, .step = g2048_step,
    .draw = g2048_draw, .score = g2048_score, .over = g2048_over,
};
