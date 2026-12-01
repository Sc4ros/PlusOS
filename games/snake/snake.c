// Snake (PlusOS) : le serpent grandit en mangeant et accélère peu à peu.
// Flèches : tourner. Toucher un mur ou son propre corps termine la partie.
#include "snake.h"
#include <string.h>

#define CELL 12
#define OX PLUS_SAFE_X
#define OY (PLUS_UI_BAR_H + 3)

static struct snake_state s;

/* Les cases occupées par le corps, pour placer la nourriture et tester les
   collisions en temps constant. */
static uint8_t occ[SNAKE_W * SNAKE_H];

static int idx(int x, int y) { return y * SNAKE_W + x; }

struct snake_state const *snake_state(void) { return &s; }

void snake_set_food(int x, int y)
{
    s.food_x = x;
    s.food_y = y;
}

static void place_food(void)
{
    int free_cells = SNAKE_W * SNAKE_H - s.len;
    if(free_cells <= 0) { s.food_x = s.food_y = -1; return; }
    int k = (int)plus_rand_range((uint32_t)free_cells);
    for(int i = 0; i < SNAKE_W * SNAKE_H; i++) {
        if(occ[i]) continue;
        if(k-- == 0) {
            s.food_x = i % SNAKE_W;
            s.food_y = i / SNAKE_W;
            return;
        }
    }
}

static void snake_start(void)
{
    memset(&s, 0, sizeof s);
    memset(occ, 0, sizeof occ);
    s.len = 4;
    for(int i = 0; i < s.len; i++) {
        /* body[0] = tête */
        s.body[i].x = (int8_t)(SNAKE_W / 2 - i);
        s.body[i].y = SNAKE_H / 2;
        occ[idx(s.body[i].x, s.body[i].y)] = 1;
    }
    s.dir = SNAKE_RIGHT;
    s.interval = 150;
    s.next_step = s.interval;
    place_food();
}

static bool opposite(int a, int b)
{
    return (a ^ b) == 1;   /* HAUT/BAS = 0/1, GAUCHE/DROITE = 2/3 */
}

static void snake_key(plus_key_t key, bool repeat)
{
    if(repeat || s.over) return;
    int d;
    switch(key) {
    case PLUS_KEY_UP: d = SNAKE_UP; break;
    case PLUS_KEY_DOWN: d = SNAKE_DOWN; break;
    case PLUS_KEY_LEFT: d = SNAKE_LEFT; break;
    case PLUS_KEY_RIGHT: d = SNAKE_RIGHT; break;
    default: return;
    }
    /* Jusqu'à deux virages d'avance : on peut faire demi-tour en deux
       appuis rapides sans se mordre. */
    int last = s.queued ? s.queue[s.queued - 1] : s.dir;
    if(d == last || opposite(d, last) || s.queued == 2) return;
    s.queue[s.queued++] = (int8_t)d;
}

void snake_advance(void)
{
    if(s.over) return;
    if(s.queued) {
        s.dir = s.queue[0];
        s.queue[0] = s.queue[1];
        s.queued--;
    }
    static int const dx[4] = { 0, 0, -1, 1 }, dy[4] = { -1, 1, 0, 0 };
    int nx = s.body[0].x + dx[s.dir], ny = s.body[0].y + dy[s.dir];
    bool eat = (nx == s.food_x && ny == s.food_y);

    if(nx < 0 || ny < 0 || nx >= SNAKE_W || ny >= SNAKE_H) { s.over = true; return; }
    /* La queue avance en même temps : on peut entrer dans sa case, sauf si
       on mange (le serpent grandit et la queue reste). */
    struct snake_cell tail = s.body[s.len - 1];
    if(!eat) occ[idx(tail.x, tail.y)] = 0;
    if(occ[idx(nx, ny)]) { s.over = true; return; }

    if(eat && s.len < SNAKE_MAX) s.len++;
    memmove(&s.body[1], &s.body[0], (size_t)(s.len - 1) * sizeof s.body[0]);
    s.body[0].x = (int8_t)nx;
    s.body[0].y = (int8_t)ny;
    occ[idx(nx, ny)] = 1;

    if(eat) {
        s.score += 10;
        if(s.interval > 70) s.interval -= 4;
        place_food();
        if(s.food_x < 0) s.over = true;   /* plateau rempli : gagné */
    }
}

static bool snake_step(uint32_t now)
{
    bool moved = false;
    while(!s.over && (int32_t)(now - s.next_step) >= 0) {
        snake_advance();
        s.next_step += s.interval;
        moved = true;
    }
    return moved;
}

static void snake_draw(void)
{
    plus_color_t bg1 = PLUS_RGB(24, 44, 34), bg2 = PLUS_RGB(28, 50, 38);
    plus_color_t body = PLUS_RGB(120, 220, 110), head = PLUS_RGB(180, 250, 120);
    plus_color_t edge = PLUS_RGB(60, 150, 70);

    plus_gfx_clear(PLUS_RGB(14, 26, 20));
    game_hud("Snake", s.score);

    /* Damier discret */
    for(int y = 0; y < SNAKE_H; y++)
        for(int x = 0; x < SNAKE_W; x++)
            plus_gfx_fill_rect(OX + x * CELL, OY + y * CELL, CELL, CELL,
                ((x + y) & 1) ? bg1 : bg2);

    /* Nourriture : une baie ronde avec un reflet */
    if(s.food_x >= 0) {
        int cx = OX + s.food_x * CELL + CELL / 2, cy = OY + s.food_y * CELL + CELL / 2;
        plus_gfx_fill_circle(cx, cy, 4, PLUS_RGB(240, 70, 80));
        plus_gfx_pixel(cx - 1, cy - 2, PLUS_RGB(255, 200, 200));
        plus_gfx_vline(cx, cy - 7, cy - 5, PLUS_RGB(90, 170, 60));
    }

    /* Corps : chaque segment est relié au suivant pour un tracé continu. */
    for(int i = s.len - 1; i >= 0; i--) {
        int x = OX + s.body[i].x * CELL, y = OY + s.body[i].y * CELL;
        plus_gfx_fill_rect(x + 1, y + 1, CELL - 2, CELL - 2, i ? body : head);
        if(i > 0) {
            int px = s.body[i - 1].x - s.body[i].x, py = s.body[i - 1].y - s.body[i].y;
            if(px) plus_gfx_fill_rect(x + (px > 0 ? CELL - 1 : -1), y + 1, 2, CELL - 2, body);
            if(py) plus_gfx_fill_rect(x + 1, y + (py > 0 ? CELL - 1 : -1), CELL - 2, 2, body);
        }
        plus_gfx_hline(x + 1, x + CELL - 2, y + CELL - 2, edge);
    }

    /* Yeux, tournés dans le sens de la marche */
    int hx = OX + s.body[0].x * CELL, hy = OY + s.body[0].y * CELL;
    int ex1, ey1, ex2, ey2;
    if(s.dir == SNAKE_UP || s.dir == SNAKE_DOWN) {
        ey1 = ey2 = hy + (s.dir == SNAKE_UP ? 3 : CELL - 5);
        ex1 = hx + 3; ex2 = hx + CELL - 5;
    }
    else {
        ex1 = ex2 = hx + (s.dir == SNAKE_LEFT ? 3 : CELL - 5);
        ey1 = hy + 3; ey2 = hy + CELL - 5;
    }
    plus_gfx_fill_rect(ex1, ey1, 2, 2, PLUS_RGB(20, 30, 20));
    plus_gfx_fill_rect(ex2, ey2, 2, 2, PLUS_RGB(20, 30, 20));

    plus_gfx_rect(OX - 1, OY - 1, SNAKE_W * CELL + 2, SNAKE_H * CELL + 2, edge);
}

static int32_t snake_score(void) { return s.score; }
static bool snake_over(void) { return s.over; }

plus_game_t const game_snake = {
    .save_id = "SNAKE",
    .name_fr = "Snake", .name_en = "Snake",
    .help_fr = "Flèches : tourner. Mange les baies pour grandir, évite les "
               "murs et ta queue. Le serpent accélère à chaque baie.",
    .help_en = "Arrows: turn. Eat berries to grow, avoid the walls and your "
               "tail. The snake speeds up with every berry.",
    .start = snake_start, .key = snake_key, .step = snake_step,
    .draw = snake_draw, .score = snake_score, .over = snake_over,
};
