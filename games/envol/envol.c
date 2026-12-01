// Envol (PlusOS) : un avion en papier passe entre des colonnes.
// OK, ↑ ou EXE : battre des ailes (remonter). Chaque colonne passée : +1.
// Jeu original dans le genre « une touche, des obstacles ».
#include "envol.h"
#include <stdio.h>
#include <string.h>

#define TOP (PLUS_UI_BAR_H)
#define GROUND (PLUS_SAFE_Y + PLUS_SAFE_H - 14)
#define PLANE_X 90
#define PLANE_W 20
#define PLANE_H 12
#define COL_W 28
#define COL_SPACING 140
#define SCROLL 20          /* 1/16 px par étape : 125 px/s */
#define GRAVITY 1
#define FLAP (-36)        /* un coup d'aile : environ 40 px de montée */
#define MAX_FALL 70

static struct envol_state s;

struct envol_state *envol_state(void) { return &s; }
int envol_plane_x(void) { return PLANE_X; }
int envol_ground_y(void) { return GROUND; }

static void place_col(struct envol_col *c, int32_t x)
{
    c->x = x;
    /* Le passage rétrécit avec le score, jusqu'à 48 pixels. */
    c->gap_h = 70 - (int)(s.score / 3) * 2;
    if(c->gap_h < 48) c->gap_h = 48;
    int lo = TOP + 12 + c->gap_h / 2, hi = GROUND - 12 - c->gap_h / 2;
    c->gap_y = lo + (int)plus_rand_range((uint32_t)(hi - lo + 1));
    c->passed = false;
}

static void envol_start(void)
{
    memset(&s, 0, sizeof s);
    s.y = (TOP + GROUND) / 2 * ENVOL_FX;
    for(int i = 0; i < ENVOL_COLS; i++)
        place_col(&s.cols[i], (int32_t)(PLUS_W + 40 + i * COL_SPACING) * ENVOL_FX);
    s.next_tick = ENVOL_TICK_MS;
}

void envol_flap(void)
{
    if(s.over) return;
    s.started = true;
    s.vy = FLAP;
}

static bool hits(void)
{
    int py = s.y / ENVOL_FX;
    if(py - PLANE_H / 2 < TOP || py + PLANE_H / 2 >= GROUND) return true;
    for(int i = 0; i < ENVOL_COLS; i++) {
        int cx = s.cols[i].x / ENVOL_FX;
        if(PLANE_X + PLANE_W / 2 - 2 < cx || PLANE_X - PLANE_W / 2 + 2 > cx + COL_W) continue;
        int g = s.cols[i].gap_y, h = s.cols[i].gap_h / 2;
        if(py - PLANE_H / 2 + 1 < g - h || py + PLANE_H / 2 - 1 > g + h) return true;
    }
    return false;
}

void envol_tick(void)
{
    if(s.over) return;
    s.ticks++;
    if(!s.started) {
        /* L'avion plane doucement en attendant le premier coup d'aile. */
        s.y = ((TOP + GROUND) / 2 + ((s.ticks / 12) % 4 < 2 ? 0 : 2)) * ENVOL_FX;
        return;
    }
    s.vy += GRAVITY;
    if(s.vy > MAX_FALL) s.vy = MAX_FALL;
    s.y += s.vy;

    int32_t rightmost = 0;
    for(int i = 0; i < ENVOL_COLS; i++) if(s.cols[i].x > rightmost) rightmost = s.cols[i].x;
    for(int i = 0; i < ENVOL_COLS; i++) {
        struct envol_col *c = &s.cols[i];
        c->x -= SCROLL;
        if(!c->passed && c->x / ENVOL_FX + COL_W < PLANE_X - PLANE_W / 2) {
            c->passed = true;
            s.score++;
        }
        if(c->x / ENVOL_FX + COL_W < 0) place_col(c, rightmost + COL_SPACING * ENVOL_FX);
    }
    if(hits()) s.over = true;
}

static void envol_key(plus_key_t key, bool repeat)
{
    if(repeat) return;
    if(key == PLUS_KEY_OK || key == PLUS_KEY_UP || key == PLUS_KEY_EXE ||
       key == PLUS_KEY_SHIFT)
        envol_flap();
}

static bool envol_step(uint32_t now)
{
    bool moved = false;
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        envol_tick();
        s.next_tick += ENVOL_TICK_MS;
        moved = true;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + ENVOL_TICK_MS;
    return moved;
}

static void draw_plane(int x, int y, int tilt)
{
    /* Avion en papier : deux triangles, la pointe vers la droite. */
    plus_color_t white = PLUS_WHITE, fold = PLUS_RGB(170, 190, 220);
    for(int i = 0; i < PLANE_W; i++) {
        int h = (PLANE_W - i) * (PLANE_H / 2) / PLANE_W;
        int dy = tilt * (i - PLANE_W / 2) / 8;
        plus_gfx_vline(x - PLANE_W / 2 + i, y - h + dy, y + dy, white);
        plus_gfx_vline(x - PLANE_W / 2 + i, y + dy, y + h / 2 + dy, fold);
    }
    plus_gfx_line(x - PLANE_W / 2, y - tilt, x + PLANE_W / 2, y + tilt, PLUS_RGB(110, 130, 170));
}

static void envol_draw(void)
{
    /* Ciel de fin de journée : du violet en haut à l'orangé à l'horizon */
    for(int y = TOP; y < GROUND; y++) {
        int k = (y - TOP) * 256 / (GROUND - TOP);
        plus_gfx_hline(0, PLUS_W - 1, y,
            PLUS_RGB(90 + k * 150 / 256, 90 + k * 80 / 256, 170 - k * 40 / 256));
    }
    /* Montagnes lointaines en dents de scie, qui défilent lentement */
    int shift = (int)(s.ticks / 5) % 90;
    for(int x = 0; x < PLUS_W; x++) {
        int t = (x + shift) % 90;
        int h = 14 + (t < 45 ? t : 90 - t) * 2 / 3;
        plus_gfx_vline(x, GROUND - h, GROUND - 1, PLUS_RGB(120, 100, 160));
    }

    for(int i = 0; i < ENVOL_COLS; i++) {
        int x = s.cols[i].x / ENVOL_FX, g = s.cols[i].gap_y, h = s.cols[i].gap_h / 2;
        /* En haut : une colonne de nuages, au bord inférieur arrondi */
        plus_color_t cloud = PLUS_RGB(240, 236, 250), shade = PLUS_RGB(200, 192, 225);
        plus_gfx_fill_rect(x, TOP, COL_W, g - h - TOP - 6, cloud);
        for(int k = 0; k < 3; k++)
            plus_gfx_fill_circle(x + 5 + k * 9, g - h - 7, 6, cloud);
        plus_gfx_vline(x + COL_W - 1, TOP, g - h - 10, shade);
        /* En bas : un immeuble aux fenêtres allumées */
        plus_color_t wall = PLUS_RGB(60, 50, 90), win = PLUS_RGB(255, 210, 120);
        plus_gfx_fill_rect(x, g + h, COL_W, GROUND - g - h, wall);
        plus_gfx_fill_rect(x - 2, g + h, COL_W + 4, 3, PLUS_RGB(90, 80, 130));
        for(int wy = g + h + 7; wy < GROUND - 4; wy += 8)
            for(int wx = x + 4; wx < x + COL_W - 4; wx += 7)
                if(((wx / 7) + (wy / 8) + i) % 3)   /* certaines fenêtres sont éteintes */
                    plus_gfx_fill_rect(wx, wy, 3, 4, win);
    }
    /* Rue : asphalte et marquage qui défile */
    plus_gfx_fill_rect(0, GROUND, PLUS_W, PLUS_H - GROUND, PLUS_RGB(50, 46, 64));
    for(int x = -(int)(s.ticks * 5 / 4) % 20; x < PLUS_W; x += 20)
        plus_gfx_fill_rect(x, GROUND + 5, 10, 2, PLUS_RGB(230, 200, 110));

    int tilt = s.vy / 10;
    if(tilt > 4) tilt = 4;
    if(tilt < -4) tilt = -4;
    draw_plane(PLANE_X, s.y / ENVOL_FX, tilt);

    game_hud("Envol", s.score);
    struct plus_text_style st = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_CENTER, 3 };
    char num[12];
    snprintf(num, sizeof num, "%ld", (long)s.score);
    plus_text_ex(PLUS_W / 2, TOP + 10, &st, num);
    if(!s.started) {
        st.scale = 1;
        st.fg = PLUS_WHITE;
        plus_text_ex(PLUS_W / 2, (TOP + GROUND) / 2 + 24, &st,
            PLUS_TR("OK : battre des ailes", "OK: flap"));
    }
}

static int32_t envol_score(void) { return s.score; }
static bool envol_over(void) { return s.over; }

plus_game_t const game_envol = {
    .save_id = "ENVOL",
    .name_fr = "Envol", .name_en = "Glide",
    .help_fr = "OK, ↑ ou EXE : l'avion remonte. Passe entre les colonnes sans "
               "les toucher. Les passages rétrécissent peu à peu.",
    .help_en = "OK, ↑ or EXE: the plane climbs. Fly between the columns "
               "without touching them. The gaps get narrower.",
    .start = envol_start, .key = envol_key, .step = envol_step,
    .draw = envol_draw, .score = envol_score, .over = envol_over,
};
