// Orbite (PlusOS) : tir spatial original. Repousse les vagues de vaisseaux.
// Maintenir ← → : se déplacer. Maintenir OK ou ↑ : tirer. 3 vies.
#include "orbite.h"
#include <string.h>

#define TOP (PLUS_UI_BAR_H + 2)
#define BOTTOM (PLUS_SAFE_Y + PLUS_SAFE_H)
#define SHIP_Y (BOTTOM - 16)
#define SHIP_W 18
#define EN_W 18
#define EN_H 12
#define GAP_X 10
#define GAP_Y 8

static struct orbite_state s;

struct orbite_state *orbite_state(void) { return &s; }

void orbite_new_wave(void)
{
    for(int r = 0; r < OR_ROWS; r++)
        for(int c = 0; c < OR_COLS; c++) s.alive[r][c] = true;
    s.left = OR_ROWS * OR_COLS;
    s.fx = PLUS_SAFE_X + 20;
    s.fy = TOP + 14;
    s.fdir = 1;
    s.wave++;
    s.fspeed = 16 - 2 * s.wave;
    if(s.fspeed < 4) s.fspeed = 4;
    for(int i = 0; i < OR_BOMBS; i++) s.bombs[i].on = false;
}

static void orbite_start(void)
{
    memset(&s, 0, sizeof s);
    s.lives = 3;
    s.ship_x = PLUS_W / 2;
    orbite_new_wave();
    s.next_tick = OR_TICK_MS;
}

static int en_x(int c) { return s.fx + c * (EN_W + GAP_X); }
static int en_y(int r) { return s.fy + r * (EN_H + GAP_Y); }

static void lose_life(void)
{
    if(s.invincible) return;
    s.lives--;
    s.invincible = 150;
    if(s.lives <= 0) s.over = true;
}

void orbite_tick(int dir, bool fire)
{
    if(s.over) return;
    s.ticks++;
    if(s.invincible) s.invincible--;

    s.ship_x += dir * 3;
    int lo = PLUS_SAFE_X + SHIP_W / 2, hi = PLUS_SAFE_X + PLUS_SAFE_W - SHIP_W / 2;
    if(s.ship_x < lo) s.ship_x = lo;
    if(s.ship_x > hi) s.ship_x = hi;

    if(s.cooldown) s.cooldown--;
    if(fire && !s.cooldown) {
        for(int i = 0; i < OR_SHOTS; i++)
            if(!s.shots[i].on) {
                s.shots[i].on = true;
                s.shots[i].x = (int16_t)s.ship_x;
                s.shots[i].y = (int16_t)(SHIP_Y - 4);
                s.cooldown = 22;
                break;
            }
    }

    /* Formation : un pas toutes les fspeed étapes ; au bord, elle descend. */
    if(++s.fcount >= s.fspeed) {
        s.fcount = 0;
        int minc = OR_COLS, maxc = -1, maxr = -1;
        for(int r = 0; r < OR_ROWS; r++)
            for(int c = 0; c < OR_COLS; c++)
                if(s.alive[r][c]) {
                    if(c < minc) minc = c;
                    if(c > maxc) maxc = c;
                    if(r > maxr) maxr = r;
                }
        int nx = s.fx + 3 * s.fdir;
        if(en_x(minc) + (nx - s.fx) < PLUS_SAFE_X + 2 ||
           en_x(maxc) + EN_W + (nx - s.fx) > PLUS_SAFE_X + PLUS_SAFE_W - 2) {
            s.fdir = -s.fdir;
            s.fy += 6;
        }
        else {
            s.fx = nx;
        }
        if(maxr >= 0 && en_y(maxr) + EN_H >= SHIP_Y) {   /* la formation arrive en bas */
            s.lives = 0;
            s.over = true;
            return;
        }
    }

    /* Tirs du joueur */
    for(int i = 0; i < OR_SHOTS; i++) {
        struct or_shot *b = &s.shots[i];
        if(!b->on) continue;
        b->y -= 5;
        if(b->y < TOP) { b->on = false; continue; }
        for(int r = 0; r < OR_ROWS && b->on; r++)
            for(int c = 0; c < OR_COLS; c++) {
                if(!s.alive[r][c]) continue;
                int ex = en_x(c), ey = en_y(r);
                if(b->x >= ex && b->x < ex + EN_W && b->y >= ey && b->y < ey + EN_H) {
                    s.alive[r][c] = false;
                    s.left--;
                    s.score += (OR_ROWS - r) * 10;
                    b->on = false;
                    break;
                }
            }
    }
    if(s.left == 0) {
        s.score += 100 * s.wave;
        orbite_new_wave();
        return;
    }

    /* Bombes ennemies : le plus bas d'une colonne au hasard tire parfois. */
    if(plus_rand_range(100) < (uint32_t)(2 + s.wave)) {
        int c = (int)plus_rand_range(OR_COLS);
        for(int r = OR_ROWS - 1; r >= 0; r--)
            if(s.alive[r][c]) {
                for(int i = 0; i < OR_BOMBS; i++)
                    if(!s.bombs[i].on) {
                        s.bombs[i].on = true;
                        s.bombs[i].x = (int16_t)(en_x(c) + EN_W / 2);
                        s.bombs[i].y = (int16_t)(en_y(r) + EN_H);
                        break;
                    }
                break;
            }
    }
    for(int i = 0; i < OR_BOMBS; i++) {
        struct or_shot *b = &s.bombs[i];
        if(!b->on) continue;
        b->y += 3;
        if(b->y > BOTTOM) { b->on = false; continue; }
        if(b->y >= SHIP_Y && b->y < SHIP_Y + 12 && b->x > s.ship_x - SHIP_W / 2 &&
           b->x < s.ship_x + SHIP_W / 2) {
            b->on = false;
            lose_life();
        }
    }
}

static void orbite_key(plus_key_t key, bool repeat)
{
    (void)key;
    (void)repeat;   /* déplacements et tirs se lisent par l'état des touches */
}

static bool orbite_step(uint32_t now)
{
    int dir = plus_key_down(PLUS_KEY_RIGHT) - plus_key_down(PLUS_KEY_LEFT);
    bool fire = plus_key_down(PLUS_KEY_OK) || plus_key_down(PLUS_KEY_UP) ||
                plus_key_down(PLUS_KEY_EXE);
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        orbite_tick(dir, fire);
        s.next_tick += OR_TICK_MS;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + OR_TICK_MS;
    return true;
}

/* Ennemi : soucoupe à deux tons selon la rangée. */
static void draw_enemy(int x, int y, int r, int frame)
{
    static plus_color_t const body[OR_ROWS] = {
        PLUS_RGB(240, 90, 120), PLUS_RGB(250, 170, 60), PLUS_RGB(120, 210, 110),
        PLUS_RGB(90, 170, 250) };
    plus_color_t c = body[r];
    plus_gfx_fill_round_rect(x + 2, y + 3, EN_W - 4, 6, 3, c);
    plus_gfx_fill_round_rect(x + 5, y, EN_W - 10, 5, 2, plus_color_mix(c, PLUS_WHITE, 120));
    int leg = frame ? 1 : 0;
    plus_gfx_vline(x + 3 + leg, y + 9, y + 11, c);
    plus_gfx_vline(x + EN_W - 4 - leg, y + 9, y + 11, c);
    plus_gfx_pixel(x + 7, y + 5, PLUS_RGB(20, 20, 40));
    plus_gfx_pixel(x + EN_W - 8, y + 5, PLUS_RGB(20, 20, 40));
}

static void orbite_draw(void)
{
    plus_gfx_clear(PLUS_RGB(6, 8, 22));
    /* Étoiles qui défilent (positions calculées, sans état) */
    for(int i = 0; i < 48; i++) {
        int speed = 1 + i % 3;
        int x = PLUS_SAFE_X + (i * 97) % PLUS_SAFE_W;
        int y = TOP + (int)((i * 53 + s.ticks * speed / 4) % (uint32_t)(BOTTOM - TOP));
        plus_gfx_pixel(x, y, speed == 3 ? PLUS_RGB(200, 210, 255) : PLUS_RGB(80, 90, 140));
    }
    int frame = (int)(s.ticks / 40) % 2;
    for(int r = 0; r < OR_ROWS; r++)
        for(int c = 0; c < OR_COLS; c++)
            if(s.alive[r][c]) draw_enemy(en_x(c), en_y(r), r, frame);
    for(int i = 0; i < OR_SHOTS; i++)
        if(s.shots[i].on) plus_gfx_fill_rect(s.shots[i].x - 1, s.shots[i].y, 2, 6, PLUS_RGB(255, 240, 120));
    for(int i = 0; i < OR_BOMBS; i++)
        if(s.bombs[i].on) plus_gfx_fill_rect(s.bombs[i].x - 1, s.bombs[i].y, 3, 5, PLUS_RGB(255, 90, 90));

    /* Vaisseau (clignote pendant l'invincibilité) */
    if(!s.over && (s.invincible / 8) % 2 == 0) {
        int x = s.ship_x, y = SHIP_Y;
        for(int i = 0; i < 9; i++)
            plus_gfx_hline(x - i, x + i, y + 2 + i, PLUS_RGB(220, 230, 255));
        plus_gfx_fill_rect(x - 1, y - 2, 3, 6, PLUS_RGB(120, 200, 255));
        plus_gfx_fill_rect(x - 9, y + 10, 4, 2, PLUS_RGB(255, 150, 60));
        plus_gfx_fill_rect(x + 6, y + 10, 4, 2, PLUS_RGB(255, 150, 60));
    }
    game_hud("Orbite", s.score);
    for(int i = 0; i < s.lives; i++) {
        int x = PLUS_SAFE_X + 8 + i * 12, y = BOTTOM - 8;
        for(int k = 0; k < 4; k++) plus_gfx_hline(x - k, x + k, y + k, PLUS_RGB(220, 230, 255));
    }
    plus_textf(PLUS_SAFE_X + PLUS_SAFE_W - 64, BOTTOM - 11, PLUS_RGB(140, 150, 200),
        PLUS_TR("Vague %d", "Wave %d"), s.wave);
}

static int32_t orbite_score(void) { return s.score; }
static bool orbite_over(void) { return s.over; }

plus_game_t const game_orbite = {
    .save_id = "ORBITE",
    .name_fr = "Orbite", .name_en = "Orbit",
    .help_fr = "Maintiens ← → pour bouger et OK pour tirer. Détruis chaque "
               "vague avant qu'elle n'arrive en bas. 3 vies.",
    .help_en = "Hold ← → to move and OK to shoot. Destroy each wave before it "
               "reaches the bottom. 3 lives.",
    .start = orbite_start, .key = orbite_key, .step = orbite_step,
    .draw = orbite_draw, .score = orbite_score, .over = orbite_over,
};
