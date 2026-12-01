// Sauts (PlusOS) : jeu de plateformes original en 3 niveaux.
//
// Pix, un petit robot à écharpe, court vers le drapeau. ← → : courir ;
// OK, ↑ ou EXE : sauter (plus longtemps tenu = plus haut). Écrase les
// « bloups » en leur sautant dessus, évite les pics et les trous.
//
// Cases : '#' sol, '=' briques, '-' planche traversable par dessous,
// '^' pics, 'o' pièce, 'C' balise de reprise, 'F' drapeau d'arrivée,
// 'P' départ, 'E' bloup.
#include "sauts.h"
#include <plus/fixed.h>
#include <stdio.h>
#include <string.h>

/* --- Réglages de la physique (en 1/256 px par étape de 10 ms) --- */
#define RUN_MAX 243               /* 0,95 px : environ 95 px/s */
#define RUN_ACC 30
#define AIR_ACC 20
#define FRICTION 40
#define GRAVITY 28
#define JUMP_V 780                /* environ 3,5 cases de haut */
#define JUMP_CUT 256              /* vitesse gardée si on lâche le saut */
#define FALL_MAX 1100
#define STOMP_V 560
#define COYOTE 7                  /* étapes pendant lesquelles on peut encore sauter */
#define JUMP_BUF 9
#define EN_W 12
#define EN_H 10
#define EN_SPEED 90

#define MAP_Y (PLUS_H - SA_ROWS * SA_TILE)    /* haut de la carte à l'écran */

/* Niveaux : 16 lignes chacun, la ligne 0 en haut. */
static char const *const level1[SA_ROWS] = {
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "................................................................................................",
    "........................oo..........oooo.......................................ooo..............",
    "............oo......................====........................................................",
    "......ooo.........oo........................................ooo.................##..............",
    "........................##........................##...........................###..............",
    "..P.........##..........##.....E.................###....E.......^...C.........####.........F....",
    "##################..######################...###########################..######################",
    "##################..######################...###########################..######################",
};
static char const *const level2[SA_ROWS] = {
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "................................................................................................................",
    "....................................ooo.....................................ooooo...............................",
    "........oooo........................---.....................................=====..................oo...........",
    "........----........................................#...##......................................................",
    "...........................##......................##...##.........................................##...........",
    "..P...................E....##..^^...........E.....###...##....C...^^....E................^....E....##......F....",
    "##############...###################...##############...##########################...###########################",
    "##############...###################...##############...##########################...###########################",
};
static char const *const level3[SA_ROWS] = {
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "............................................................................................................................",
    "....................................................................ooo.....................................................",
    "..............oo....................................................---.....................................................",
    "............................................................................................................................",
    "..........#...##................................................---.......................##...##.............oooo..........",
    ".........##...##.................................##...##.................................###...##...........................",
    "..P.....###...##....E....^^..........^..E...E....##...##....C...^^^^^^^^...........E....####...##.......^^...E.........F....",
    "###########...#################...#################...######################...#############...#############################",
    "###########...#################...#################...######################...#############...#############################",
};

static char const *const *const levels[SA_LEVELS] = { level1, level2, level3 };

static struct sauts_state s;

struct sauts_state *sauts_state(void) { return &s; }

static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

char sauts_tile(int tx, int ty)
{
    if(tx < 0 || tx >= s.w) return '#';
    if(ty < 0 || ty >= SA_ROWS) return '.';
    return s.map[ty][tx];
}

static bool solid(char c) { return c == '#' || c == '='; }

/* Une case pleine touche-t-elle le rectangle (en 1/256 px) ? */
static bool box_solid(int x, int y, int w, int h)
{
    int x0 = fdiv(x >> 8, SA_TILE), x1 = fdiv((x + w * SA_FX - 1) >> 8, SA_TILE);
    int y0 = fdiv(y >> 8, SA_TILE), y1 = fdiv((y + h * SA_FX - 1) >> 8, SA_TILE);
    for(int ty = y0; ty <= y1; ty++)
        for(int tx = x0; tx <= x1; tx++)
            if(solid(sauts_tile(tx, ty))) return true;
    return false;
}

void sauts_load_level(int level)
{
    char const *const *src = levels[level];
    s.level = level;
    s.w = (int)strlen(src[0]);
    s.n_en = 0;
    for(int y = 0; y < SA_ROWS; y++)
        for(int x = 0; x < s.w; x++) {
            char c = src[y][x];
            if(c == 'P') {
                s.spawn_x = (x * SA_TILE + (SA_TILE - SA_PW) / 2) * SA_FX;
                s.spawn_y = ((y + 1) * SA_TILE - SA_PH) * SA_FX;
                c = '.';
            }
            else if(c == 'E') {
                if(s.n_en < SA_MAX_EN) {
                    struct sa_enemy *e = &s.en[s.n_en++];
                    e->x = x * SA_TILE * SA_FX;
                    e->y = ((y + 1) * SA_TILE - EN_H) * SA_FX;
                    e->dir = -1;
                    e->alive = true;
                    e->squash = 0;
                }
                c = '.';
            }
            s.map[y][x] = c;
        }
    s.px = s.spawn_x;
    s.py = s.spawn_y;
    s.vx = s.vy = 0;
    s.facing = 1;
    s.on_ground = false;
    s.coyote = s.jump_buf = 0;
    s.invincible = s.dead_timer = s.win_timer = 0;
    s.level_ticks = 0;
    s.cam = 0;
}

static void sauts_start(void)
{
    memset(&s, 0, sizeof s);
    s.lives = 3;
    sauts_load_level(0);
    s.next_tick = SA_TICK_MS;
}

void sauts_press_jump(void) { s.jump_buf = JUMP_BUF; }

static void hurt(bool always)
{
    if(s.dead_timer || s.win_timer) return;
    if(s.invincible && !always) return;
    s.lives--;
    s.dead_timer = 70;
    s.vx = 0;
    s.vy = -JUMP_V / 2;
}

static void respawn(void)
{
    if(s.lives <= 0) {
        s.over = true;
        return;
    }
    s.px = s.spawn_x;
    s.py = s.spawn_y;
    s.vx = s.vy = 0;
    s.invincible = 120;
}

static void move_x(void)
{
    int nx = s.px + s.vx;
    if(!box_solid(nx, s.py, SA_PW, SA_PH)) {
        s.px = nx;
        return;
    }
    if(s.vx > 0) {
        int tx = fdiv((nx + SA_PW * SA_FX - 1) >> 8, SA_TILE);
        s.px = (tx * SA_TILE - SA_PW) * SA_FX;
    }
    else {
        int tx = fdiv(nx >> 8, SA_TILE);
        s.px = (tx + 1) * SA_TILE * SA_FX;
    }
    s.vx = 0;
}

static void move_y(void)
{
    int ny = s.py + s.vy;
    int x0 = fdiv(s.px >> 8, SA_TILE), x1 = fdiv((s.px + SA_PW * SA_FX - 1) >> 8, SA_TILE);
    s.on_ground = false;
    if(s.vy > 0) {
        int old_bottom = (s.py + SA_PH * SA_FX - 1) >> 8;
        int ty = fdiv((ny + SA_PH * SA_FX - 1) >> 8, SA_TILE);
        for(int tx = x0; tx <= x1; tx++) {
            char c = sauts_tile(tx, ty);
            if(solid(c) || (c == '-' && old_bottom < ty * SA_TILE)) {
                s.py = (ty * SA_TILE - SA_PH) * SA_FX;
                s.vy = 0;
                s.on_ground = true;
                return;
            }
        }
    }
    else if(s.vy < 0) {
        int ty = fdiv(ny >> 8, SA_TILE);
        for(int tx = x0; tx <= x1; tx++)
            if(solid(sauts_tile(tx, ty))) {
                s.py = (ty + 1) * SA_TILE * SA_FX;
                s.vy = 0;
                return;
            }
    }
    s.py = ny;
}

/* Pièces, pics, balises et drapeau sous la boîte du joueur. */
static void touch_tiles(void)
{
    int l = s.px >> 8, t = s.py >> 8, r = l + SA_PW - 1, b = t + SA_PH - 1;
    for(int ty = fdiv(t, SA_TILE); ty <= fdiv(b, SA_TILE); ty++)
        for(int tx = fdiv(l, SA_TILE); tx <= fdiv(r, SA_TILE); tx++) {
            char c = sauts_tile(tx, ty);
            if(c == 'o') {
                s.map[ty][tx] = '.';
                s.coins++;
                s.score += 10;
            }
            else if(c == '^' && b >= ty * SA_TILE + 6) {
                hurt(false);
            }
            else if(c == 'C') {
                s.map[ty][tx] = 'c';
                s.spawn_x = (tx * SA_TILE + (SA_TILE - SA_PW) / 2) * SA_FX;
                s.spawn_y = ((ty + 1) * SA_TILE - SA_PH) * SA_FX;
            }
            else if(c == 'F' && !s.win_timer) {
                int secs = (int)(s.level_ticks / 100);
                s.score += 500 + (secs < 120 ? (120 - secs) * 5 : 0);
                s.win_timer = 150;
            }
        }
}

static void enemies(void)
{
    int l = s.px >> 8, t = s.py >> 8;
    for(int i = 0; i < s.n_en; i++) {
        struct sa_enemy *e = &s.en[i];
        if(e->squash) e->squash--;
        if(!e->alive) continue;
        /* Avance, fait demi-tour devant un mur, des pics ou un trou. */
        int nx = e->x + e->dir * EN_SPEED;
        int front = e->dir > 0 ? ((nx >> 8) + EN_W) : ((nx >> 8) - 1);
        int tx = fdiv(front, SA_TILE);
        int ty = fdiv((e->y >> 8) + EN_H - 1, SA_TILE);
        char below = sauts_tile(tx, ty + 1);
        char at = sauts_tile(tx, ty);
        if(solid(at) || at == '^' || !(solid(below) || below == '-'))
            e->dir = -e->dir;
        else
            e->x = nx;

        if(s.dead_timer || s.win_timer) continue;
        int el = e->x >> 8, et = e->y >> 8;
        if(l + SA_PW <= el || l >= el + EN_W || t + SA_PH <= et || t >= et + EN_H) continue;
        int bottom = t + SA_PH;
        if(s.vy > 0 && bottom <= et + 6) {
            e->alive = false;
            e->squash = 40;
            s.vy = -STOMP_V;
            s.score += 50;
        }
        else {
            hurt(false);
        }
    }
}

void sauts_tick(int dir, bool jump_held)
{
    if(s.over) return;
    s.ticks++;

    if(s.win_timer) {
        if(--s.win_timer == 0) {
            if(s.level + 1 >= SA_LEVELS) {
                s.won = true;
                s.over = true;
            }
            else {
                sauts_load_level(s.level + 1);
            }
        }
        return;
    }
    if(s.dead_timer) {
        /* Petit saut de chute, puis reprise à la dernière balise. */
        s.vy += GRAVITY;
        s.py += s.vy;
        if(--s.dead_timer == 0) respawn();
        return;
    }
    s.level_ticks++;
    if(s.invincible) s.invincible--;

    /* Course */
    int acc = s.on_ground ? RUN_ACC : AIR_ACC;
    if(dir) {
        s.facing = dir;
        s.vx += dir * acc;
        if(s.vx > RUN_MAX) s.vx = RUN_MAX;
        if(s.vx < -RUN_MAX) s.vx = -RUN_MAX;
        s.walk++;
    }
    else if(s.on_ground) {
        if(s.vx > FRICTION) s.vx -= FRICTION;
        else if(s.vx < -FRICTION) s.vx += FRICTION;
        else s.vx = 0;
    }

    /* Saut : tolérance juste après le bord et juste avant l'atterrissage. */
    if(s.on_ground) s.coyote = COYOTE;
    else if(s.coyote) s.coyote--;
    if(s.jump_buf && s.coyote) {
        s.vy = -JUMP_V;
        s.jump_buf = 0;
        s.coyote = 0;
        s.on_ground = false;
    }
    if(s.jump_buf) s.jump_buf--;
    if(!jump_held && s.vy < -JUMP_CUT) s.vy = -JUMP_CUT;

    s.vy += GRAVITY;
    if(s.vy > FALL_MAX) s.vy = FALL_MAX;
    move_x();
    move_y();
    touch_tiles();
    enemies();

    if((s.py >> 8) > SA_ROWS * SA_TILE + 8) hurt(true);   /* tombé dans un trou */

    /* Caméra : un peu d'avance dans le sens de la course. */
    int target = (s.px >> 8) + SA_PW / 2 - PLUS_W / 2 + s.facing * 40;
    int max = s.w * SA_TILE - PLUS_W;
    if(target < 0) target = 0;
    if(target > max) target = max;
    s.cam += (target - s.cam) / 8;
    if(s.cam < 0) s.cam = 0;
    if(s.cam > max) s.cam = max;
}

static void sauts_key(plus_key_t key, bool repeat)
{
    if(repeat) return;
    if(key == PLUS_KEY_OK || key == PLUS_KEY_UP || key == PLUS_KEY_EXE) sauts_press_jump();
}

static bool jump_down(void)
{
    return plus_key_down(PLUS_KEY_OK) || plus_key_down(PLUS_KEY_UP) || plus_key_down(PLUS_KEY_EXE);
}

static bool sauts_step(uint32_t now)
{
    int dir = plus_key_down(PLUS_KEY_RIGHT) - plus_key_down(PLUS_KEY_LEFT);
    bool held = jump_down();
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        sauts_tick(dir, held);
        s.next_tick += SA_TICK_MS;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + SA_TICK_MS;
    return true;
}

/* --- Dessin --- */

struct palette { plus_color_t sky_top, sky_bottom, hill_far, hill_near, grass, dirt, dirt_dark; };

static struct palette const palettes[SA_LEVELS] = {
    { PLUS_RGB(110, 180, 245), PLUS_RGB(205, 235, 255), PLUS_RGB(150, 200, 225),
      PLUS_RGB(110, 175, 140), PLUS_RGB(90, 190, 80), PLUS_RGB(160, 110, 70), PLUS_RGB(120, 80, 50) },
    { PLUS_RGB(250, 150, 110), PLUS_RGB(255, 220, 160), PLUS_RGB(220, 150, 140),
      PLUS_RGB(170, 110, 120), PLUS_RGB(230, 170, 60), PLUS_RGB(150, 95, 80), PLUS_RGB(110, 65, 60) },
    { PLUS_RGB(30, 30, 80), PLUS_RGB(90, 70, 140), PLUS_RGB(60, 55, 110),
      PLUS_RGB(45, 45, 85), PLUS_RGB(110, 200, 190), PLUS_RGB(85, 80, 110), PLUS_RGB(60, 55, 85) },
};

static void hills(int shift, int base, int amp, int freq, plus_color_t c)
{
    for(int x = 0; x < PLUS_W; x++) {
        int a = ((x + shift) * freq) & (PLUS_ANGLES - 1);
        int h = base + (int)(plus_sin(a) * amp / PLUS_Q14) + (int)(plus_sin((a * 3 + 200) & 1023) * amp / 4 / PLUS_Q14);
        plus_gfx_vline(x, PLUS_H - h, PLUS_H - 1, c);
    }
}

static void draw_tile(char c, int tx, int ty, int x, int y, struct palette const *p)
{
    switch(c) {
    case '#': {
        bool top = !solid(sauts_tile(tx, ty - 1));
        plus_gfx_fill_rect(x, y, SA_TILE, SA_TILE, p->dirt);
        plus_gfx_pixel(x + 3 + (tx * 5) % 6, y + 6 + (tx * 3 + ty) % 4, p->dirt_dark);
        plus_gfx_pixel(x + 8 - (tx * 7) % 5, y + 3 + (tx + ty * 5) % 6, p->dirt_dark);
        if(top) {
            plus_gfx_fill_rect(x, y, SA_TILE, 3, p->grass);
            plus_gfx_pixel(x + 2 + tx % 3 * 3, y + 3, p->grass);
        }
        break;
    }
    case '=':
        plus_gfx_fill_rect(x, y, SA_TILE, SA_TILE, PLUS_RGB(190, 90, 70));
        plus_gfx_hline(x, x + SA_TILE - 1, y + 5, PLUS_RGB(120, 60, 50));
        plus_gfx_hline(x, x + SA_TILE - 1, y + 11, PLUS_RGB(120, 60, 50));
        plus_gfx_vline(x + 5, y, y + 5, PLUS_RGB(120, 60, 50));
        plus_gfx_vline(x + 11, y + 6, y + 11, PLUS_RGB(120, 60, 50));
        plus_gfx_hline(x, x + SA_TILE - 1, y, PLUS_RGB(230, 140, 110));
        break;
    case '-':
        plus_gfx_fill_rect(x, y, SA_TILE, 4, PLUS_RGB(200, 150, 90));
        plus_gfx_hline(x, x + SA_TILE - 1, y + 4, PLUS_RGB(130, 90, 50));
        plus_gfx_vline(x + 2, y + 5, y + 7, PLUS_RGB(130, 90, 50));
        plus_gfx_vline(x + 9, y + 5, y + 7, PLUS_RGB(130, 90, 50));
        break;
    case '^':
        for(int k = 0; k < 2; k++) {
            int cx = x + 3 + k * 6;
            for(int i = 0; i < 6; i++)
                plus_gfx_hline(cx - i / 2, cx + i / 2, y + 6 + i, i < 2 ? PLUS_RGB(240, 240, 250) : PLUS_RGB(170, 175, 190));
        }
        break;
    case 'o': {
        int phase = (int)((s.ticks / 6 + (uint32_t)tx * 3) % 8);
        static int const widths[8] = { 4, 3, 2, 1, 1, 2, 3, 4 };
        int w = widths[phase];
        plus_gfx_fill_round_rect(x + 6 - w, y + 2, 2 * w, 8, w > 1 ? 2 : 0, PLUS_RGB(250, 205, 60));
        if(w > 2) plus_gfx_vline(x + 6, y + 4, y + 7, PLUS_RGB(255, 240, 170));
        break;
    }
    case 'C': case 'c': {
        plus_gfx_vline(x + 3, y, y + SA_TILE - 1, PLUS_RGB(90, 90, 100));
        plus_color_t f = c == 'c' ? PLUS_RGB(80, 210, 120) : PLUS_RGB(170, 170, 180);
        plus_gfx_fill_rect(x + 4, y + 1, 6, 4, f);
        break;
    }
    case 'F':
        plus_gfx_fill_rect(x + 2, y + SA_TILE - 3, 8, 3, PLUS_RGB(90, 90, 100));
        plus_gfx_vline(x + 5, y - 3 * SA_TILE, y + SA_TILE - 3, PLUS_RGB(230, 230, 235));
        plus_gfx_fill_circle(x + 5, y - 3 * SA_TILE - 1, 2, PLUS_RGB(250, 205, 60));
        for(int i = 0; i < 9; i++) {
            int wave = (int)(plus_sin((int)((s.ticks * 8 + (uint32_t)i * 60) & 1023)) * 2 / PLUS_Q14);
            plus_gfx_vline(x + 6 + i, y - 3 * SA_TILE + wave, y - 3 * SA_TILE + 7 + wave - i * 7 / 9,
                PLUS_RGB(240, 80, 90));
        }
        break;
    default:
        break;
    }
}

static void draw_player(int x, int y)
{
    plus_color_t body = PLUS_RGB(60, 200, 200), dark = PLUS_RGB(30, 120, 130);
    int leg = (s.on_ground && s.vx) ? (s.walk / 6) % 2 : 0;
    /* Jambes */
    plus_gfx_fill_rect(x + 1, y + 9, 2, 2 + leg, dark);
    plus_gfx_fill_rect(x + 5, y + 9, 2, 3 - leg, dark);
    /* Corps et tête */
    plus_gfx_fill_round_rect(x - 1, y, SA_PW + 2, 10, 3, body);
    /* Écharpe qui flotte */
    plus_color_t scarf = PLUS_RGB(250, 190, 50);
    plus_gfx_hline(x - 1, x + SA_PW, y + 6, scarf);
    int tail = s.facing > 0 ? x - 4 : x + SA_PW + 1;
    int flap = (int)(s.ticks / 8 % 2);
    plus_gfx_fill_rect(tail, y + 5 + flap, 3, 2, scarf);
    /* Œil et antenne */
    int ex = s.facing > 0 ? x + 5 : x + 1;
    plus_gfx_fill_rect(ex, y + 2, 2, 3, PLUS_RGB(255, 255, 255));
    plus_gfx_pixel(ex + (s.facing > 0 ? 1 : 0), y + 3, PLUS_RGB(20, 30, 40));
    plus_gfx_vline(x + 3, y - 3, y - 1, dark);
    plus_gfx_pixel(x + 3, y - 4, PLUS_RGB(250, 90, 90));
}

static void draw_enemy(struct sa_enemy const *e, int x, int y)
{
    plus_color_t c = PLUS_RGB(150, 90, 210), light = PLUS_RGB(200, 160, 240);
    if(!e->alive) {
        if(!e->squash) return;
        plus_gfx_fill_round_rect(x, y + EN_H - 3, EN_W, 3, 1, c);
        return;
    }
    int bob = (int)(s.ticks / 12 % 2);
    plus_gfx_fill_round_rect(x, y + bob, EN_W, EN_H - bob, 5, c);
    plus_gfx_hline(x + 3, x + EN_W - 4, y + 1 + bob, light);
    int ex = e->dir > 0 ? x + 6 : x + 2;
    plus_gfx_fill_rect(ex, y + 3 + bob, 2, 2, PLUS_RGB(255, 255, 255));
    plus_gfx_fill_rect(ex + 3, y + 3 + bob, 2, 2, PLUS_RGB(255, 255, 255));
    plus_gfx_hline(x + 1, x + EN_W - 2, y + EN_H - 1, PLUS_RGB(90, 50, 140));
}

static void shadow_text(int x, int y, plus_color_t c, char const *txt)
{
    plus_text(x + 1, y + 1, PLUS_RGB(0, 0, 0), txt);
    plus_text(x, y, c, txt);
}

static void sauts_draw(void)
{
    struct palette const *p = &palettes[s.level];
    plus_gfx_gradient_v(0, PLUS_UI_BAR_H, PLUS_W, PLUS_H - PLUS_UI_BAR_H, p->sky_top, p->sky_bottom);
    if(s.level == 2)
        for(int i = 0; i < 40; i++)
            plus_gfx_pixel((i * 97 - s.cam / 6 + 4000) % PLUS_W, PLUS_UI_BAR_H + (i * 37) % 90,
                PLUS_RGB(220, 220, 255));
    hills(s.cam / 4, 70, 18, 3, p->hill_far);
    hills(s.cam / 2 + 300, 46, 14, 5, p->hill_near);

    int c0 = s.cam / SA_TILE, c1 = (s.cam + PLUS_W) / SA_TILE + 1;
    for(int ty = 0; ty < SA_ROWS; ty++)
        for(int tx = c0; tx <= c1 && tx < s.w; tx++) {
            char c = s.map[ty][tx];
            if(c != '.') draw_tile(c, tx, ty, tx * SA_TILE - s.cam, MAP_Y + ty * SA_TILE, p);
        }
    for(int i = 0; i < s.n_en; i++) {
        struct sa_enemy const *e = &s.en[i];
        draw_enemy(e, (e->x >> 8) - s.cam, MAP_Y + (e->y >> 8));
    }
    bool blink = s.invincible && (s.invincible / 6) % 2;
    if(!blink && !s.over) draw_player((s.px >> 8) - s.cam, MAP_Y + (s.py >> 8));

    game_hud(PLUS_TR("Sauts", "Jumps"), s.score);
    char buf[48];
    snprintf(buf, sizeof buf, PLUS_TR("Niveau %d/%d", "Level %d/%d"), s.level + 1, SA_LEVELS);
    shadow_text(PLUS_SAFE_X + 4, PLUS_UI_BAR_H + 3, PLUS_WHITE, buf);
    plus_gfx_fill_round_rect(PLUS_W / 2 - 16, PLUS_UI_BAR_H + 3, 8, 9, 3, PLUS_RGB(250, 205, 60));
    plus_gfx_vline(PLUS_W / 2 - 12, PLUS_UI_BAR_H + 5, PLUS_UI_BAR_H + 9, PLUS_RGB(255, 240, 170));
    snprintf(buf, sizeof buf, "%d", s.coins);
    shadow_text(PLUS_W / 2 - 4, PLUS_UI_BAR_H + 3, PLUS_RGB(250, 205, 60), buf);
    for(int i = 0; i < s.lives; i++) {
        int x = PLUS_SAFE_X + PLUS_SAFE_W - 14 - i * 14, y = PLUS_UI_BAR_H + 4;
        plus_gfx_fill_circle(x + 2, y + 3, 3, PLUS_RGB(240, 80, 90));
        plus_gfx_fill_circle(x + 7, y + 3, 3, PLUS_RGB(240, 80, 90));
        for(int k = 0; k < 5; k++) plus_gfx_hline(x - 1 + k, x + 10 - k, y + 4 + k, PLUS_RGB(240, 80, 90));
    }
    if(s.win_timer) {
        char const *msg = s.level + 1 >= SA_LEVELS ? PLUS_TR("Bravo, tout est fini !", "Well done, all clear!")
                                                   : PLUS_TR("Niveau terminé !", "Level complete!");
        plus_gfx_fill_round_rect(PLUS_W / 2 - 100, 90, 200, 30, 8, PLUS_RGB(20, 20, 40));
        struct plus_text_style st = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(PLUS_W / 2, 100, &st, msg);
    }
}

static int32_t sauts_score(void) { return s.score; }
static bool sauts_over(void) { return s.over; }
static bool sauts_won(void) { return s.won; }

plus_game_t const game_sauts = {
    .save_id = "SAUTS",
    .name_fr = "Sauts", .name_en = "Jumps",
    .help_fr = "← → courir, OK, ↑ ou EXE sauter (tiens pour sauter plus haut). Écrase "
               "les bloups en sautant dessus, évite pics et trous. 3 niveaux, 3 vies.",
    .help_en = "← → run, OK, ↑ or EXE jump (hold to jump higher). Stomp the blobs, "
               "avoid spikes and pits. 3 levels, 3 lives.",
    .start = sauts_start, .key = sauts_key, .step = sauts_step,
    .draw = sauts_draw, .score = sauts_score, .over = sauts_over, .won = sauts_won,
};
