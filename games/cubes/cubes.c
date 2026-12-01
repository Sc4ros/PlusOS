// Cubes (PlusOS) : un petit monde en cubes, en vraie 3D. Jeu original.
//
// ↑ ↓ avancer, reculer. ← → tourner. 8 2 regarder en haut, en bas.
// 4 6 pas de côté. EXE sauter. OK poser un bloc, DEL casser.
// TAB ◀ ▶ choisir le bloc. SHIFT : rendu rapide ou détaillé.
//
// Rendu : un rayon par pixel (pixels agrandis 3 ou 6 fois), parcours de la
// grille de blocs case par case (méthode d'Amanatides et Woo), en entiers.
#include "cubes.h"
#include <plus/fixed.h>
#include <stdio.h>
#include <string.h>

#define VIEW_Y PLUS_UI_BAR_H
#define VIEW_H (PLUS_H - VIEW_Y)
#define FOV 11469                 /* tan(35°) en Q14 */
#define EYE 98304                 /* yeux à 1,5 bloc au-dessus des pieds */
#define HEIGHT 111411             /* le joueur mesure 1,7 bloc */
#define HALF 19661                /* demi-largeur : 0,3 bloc */
#define SPEED 2600
#define TURN 5
#define GRAVITY 300
#define JUMP 5500
#define REACH 5                   /* portée pour poser ou casser (blocs) */
#define FOG_LEVELS 8

static struct cubes_state s;

struct cubes_state *cubes_state(void) { return &s; }

/* ===== Couleurs des blocs ===== */

/* Couleur de base de chaque bloc : dessus, côté, dessous. */
static plus_color_t const block_colors[CB_TYPES][3] = {
    [CB_GRASS]  = { PLUS_RGB(96, 176, 72), PLUS_RGB(134, 96, 62), PLUS_RGB(120, 86, 56) },
    [CB_DIRT]   = { PLUS_RGB(134, 96, 62), PLUS_RGB(124, 88, 58), PLUS_RGB(110, 80, 52) },
    [CB_STONE]  = { PLUS_RGB(136, 136, 140), PLUS_RGB(120, 120, 126), PLUS_RGB(100, 100, 106) },
    [CB_WOOD]   = { PLUS_RGB(170, 136, 86), PLUS_RGB(108, 78, 46), PLUS_RGB(170, 136, 86) },
    [CB_LEAVES] = { PLUS_RGB(64, 150, 64), PLUS_RGB(54, 130, 56), PLUS_RGB(44, 110, 48) },
    [CB_SAND]   = { PLUS_RGB(226, 210, 150), PLUS_RGB(212, 196, 138), PLUS_RGB(190, 176, 124) },
    [CB_PLANKS] = { PLUS_RGB(196, 156, 96), PLUS_RGB(180, 140, 84), PLUS_RGB(160, 124, 74) },
    [CB_BRICK]  = { PLUS_RGB(176, 82, 66), PLUS_RGB(164, 74, 60), PLUS_RGB(140, 64, 52) },
    [CB_GLASS]  = { PLUS_RGB(190, 230, 250), PLUS_RGB(170, 214, 240), PLUS_RGB(150, 196, 226) },
};
static char const *const block_names_fr[CB_TYPES] = {
    "", "Herbe", "Terre", "Pierre", "Bois", "Feuilles", "Sable", "Planches", "Briques", "Verre",
};
static char const *const block_names_en[CB_TYPES] = {
    "", "Grass", "Dirt", "Stone", "Log", "Leaves", "Sand", "Planks", "Bricks", "Glass",
};

#define SKY_TOP PLUS_RGB(70, 130, 220)
#define SKY_LOW PLUS_RGB(190, 220, 250)
#define FOG PLUS_RGB(200, 222, 245)

/* Couleurs prêtes : [bloc][face 0..3][brume][clair/foncé]. Faces : dessus,
   côté x, côté z, dessous. */
static plus_color_t palette[CB_TYPES][4][FOG_LEVELS][2];
static plus_color_t sky[32];
static bool palette_ready;

static void make_palette(void)
{
    for(int b = 1; b < CB_TYPES; b++) {
        for(int f = 0; f < 4; f++) {
            plus_color_t base = block_colors[b][f == 0 ? 0 : f == 3 ? 2 : 1];
            /* Faces x un peu plus sombres que les faces z : le relief se lit. */
            if(f == 1) base = plus_color_mix(base, PLUS_BLACK, 30);
            for(int g = 0; g < FOG_LEVELS; g++) {
                plus_color_t c = plus_color_mix(base, FOG, g * 32);
                palette[b][f][g][0] = c;
                palette[b][f][g][1] = plus_color_mix(c, PLUS_BLACK, 26);
            }
        }
    }
    for(int i = 0; i < 32; i++) sky[i] = plus_color_mix(SKY_LOW, SKY_TOP, i * 8);
    palette_ready = true;
}

/* ===== Monde ===== */

uint8_t cubes_get(int x, int y, int z)
{
    if(x < 0 || z < 0 || x >= CB_WX || z >= CB_WZ || y >= CB_WY) return CB_AIR;
    if(y < 0) return CB_STONE;
    return s.blocks[y][z][x];
}

static void set_block(int x, int y, int z, uint8_t b)
{
    if(x < 0 || z < 0 || y < 0 || x >= CB_WX || z >= CB_WZ || y >= CB_WY) return;
    s.blocks[y][z][x] = b;
}

/* Bruit lissé : valeurs au hasard sur une grille, interpolées. */
static int smooth_noise(int8_t const grid[9][9], int x, int z, int cell)
{
    int gx = x / cell, gz = z / cell, fx = x % cell, fz = z % cell;
    int a = grid[gz][gx], b = grid[gz][gx + 1], c = grid[gz + 1][gx], d = grid[gz + 1][gx + 1];
    int top = a * (cell - fx) + b * fx, bottom = c * (cell - fx) + d * fx;
    return (top * (cell - fz) + bottom * fz) / (cell * cell);
}

void cubes_generate(void)
{
    memset(s.blocks, 0, sizeof s.blocks);
    int8_t coarse[9][9], fine[9][9];
    for(int i = 0; i < 9; i++)
        for(int j = 0; j < 9; j++) {
            coarse[i][j] = (int8_t)plus_rand_range(9);
            fine[i][j] = (int8_t)plus_rand_range(3);
        }
    for(int z = 0; z < CB_WZ; z++) {
        for(int x = 0; x < CB_WX; x++) {
            int h = 3 + smooth_noise(coarse, x, z, 4) + smooth_noise(fine, x % 8, z % 8, 1) / 2;
            if(h > CB_WY - 6) h = CB_WY - 6;
            for(int y = 0; y <= h; y++) {
                uint8_t b = y == h ? CB_GRASS : y >= h - 2 ? CB_DIRT : CB_STONE;
                if(h <= 4 && y >= h - 1) b = CB_SAND;      /* plages dans les creux */
                s.blocks[y][z][x] = b;
            }
        }
    }
    /* Arbres : tronc et feuillage */
    for(int t = 0; t < 10; t++) {
        int x = 3 + (int)plus_rand_range(CB_WX - 6), z = 3 + (int)plus_rand_range(CB_WZ - 6);
        int y = 0;
        while(y < CB_WY - 1 && s.blocks[y + 1][z][x]) y++;
        if(s.blocks[y][z][x] != CB_GRASS) continue;
        int trunk = 3 + (int)plus_rand_range(2);
        for(int dy = -2; dy <= 1; dy++)
            for(int dz = -2; dz <= 2; dz++)
                for(int dx = -2; dx <= 2; dx++) {
                    if(dx * dx + dz * dz + (dy > 0 ? 4 : 0) > 6) continue;
                    int ly = y + trunk + dy;
                    if(cubes_get(x + dx, ly, z + dz) == CB_AIR) set_block(x + dx, ly, z + dz, CB_LEAVES);
                }
        for(int dy = 1; dy <= trunk; dy++) set_block(x, y + dy, z, CB_WOOD);
    }
}

/* ===== Lancer de rayons dans la grille ===== */

struct hit {
    bool found;
    int bx, by, bz;               /* bloc touché */
    int face;                     /* 0 dessus, 1 côté x, 2 côté z, 3 dessous */
    int nx, ny, nz;               /* case vide devant la face */
    int64_t t;                    /* distance le long du rayon (Q16) */
};

static struct hit cast(int64_t ox, int64_t oy, int64_t oz, int32_t dx, int32_t dy, int32_t dz,
    int max_steps)
{
    struct hit h = { false, 0, 0, 0, 0, 0, 0, 0, 0 };
    int x = (int)(ox >> CB_FX), y = (int)(oy >> CB_FX), z = (int)(oz >> CB_FX);
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1, sz = dz < 0 ? -1 : 1;
    int64_t big = (int64_t)1 << 40;
    int64_t tdx = dx ? ((int64_t)1 << 30) / (dx < 0 ? -dx : dx) : big;
    int64_t tdy = dy ? ((int64_t)1 << 30) / (dy < 0 ? -dy : dy) : big;
    int64_t tdz = dz ? ((int64_t)1 << 30) / (dz < 0 ? -dz : dz) : big;
    int64_t fx = dx < 0 ? ox - ((int64_t)x << CB_FX) : ((int64_t)(x + 1) << CB_FX) - ox;
    int64_t fy = dy < 0 ? oy - ((int64_t)y << CB_FX) : ((int64_t)(y + 1) << CB_FX) - oy;
    int64_t fz = dz < 0 ? oz - ((int64_t)z << CB_FX) : ((int64_t)(z + 1) << CB_FX) - oz;
    int64_t mx = dx ? fx * tdx >> CB_FX : big, my = dy ? fy * tdy >> CB_FX : big;
    int64_t mz = dz ? fz * tdz >> CB_FX : big;

    for(int i = 0; i < max_steps; i++) {
        int px = x, py = y, pz = z, face;
        int64_t t;
        if(mx < my && mx < mz) { t = mx; x += sx; mx += tdx; face = 1; }
        else if(my < mz) { t = my; y += sy; my += tdy; face = sy < 0 ? 0 : 3; }
        else { t = mz; z += sz; mz += tdz; face = 2; }
        /* Sorti du monde par les côtés ou par le haut : ciel. */
        if(x < 0 || z < 0 || x >= CB_WX || z >= CB_WZ || y >= CB_WY) return h;
        if(cubes_get(x, y, z) != CB_AIR) {
            h.found = true;
            h.bx = x; h.by = y; h.bz = z;
            h.nx = px; h.ny = py; h.nz = pz;
            h.face = face;
            h.t = t;
            return h;
        }
    }
    return h;
}

/* Base de la caméra (Q14) : regard, droite, haut. */
struct camera { int32_t f[3], r[3], u[3]; };

static struct camera camera(void)
{
    struct camera c;
    int32_t cy = plus_cos(s.yaw), sy = plus_sin(s.yaw);
    int32_t cp = plus_cos(s.pitch), sp = plus_sin(s.pitch);
    c.f[0] = cy * cp >> 14; c.f[1] = sp; c.f[2] = sy * cp >> 14;
    c.r[0] = -sy; c.r[1] = 0; c.r[2] = cy;
    c.u[0] = -(cy * sp >> 14); c.u[1] = cp; c.u[2] = -(sy * sp >> 14);
    return c;
}

bool cubes_target(int *bx, int *by, int *bz, int *nx, int *ny, int *nz)
{
    struct camera c = camera();
    struct hit h = cast(s.x, s.y + EYE, s.z, c.f[0], c.f[1], c.f[2], 3 * REACH);
    if(!h.found || h.t > ((int64_t)REACH << CB_FX)) return false;
    *bx = h.bx; *by = h.by; *bz = h.bz;
    *nx = h.nx; *ny = h.ny; *nz = h.nz;
    return true;
}

/* ===== Joueur ===== */

static bool solid(int x, int y, int z)
{
    uint8_t b = cubes_get(x, y, z);
    return b != CB_AIR;
}

/* Le corps du joueur (pieds en x, y, z) touche-t-il un bloc ? */
static bool collides(int32_t x, int32_t y, int32_t z)
{
    int x0 = (x - HALF) >> CB_FX, x1 = (x + HALF - 1) >> CB_FX;
    int z0 = (z - HALF) >> CB_FX, z1 = (z + HALF - 1) >> CB_FX;
    int y0 = y >> CB_FX, y1 = (y + HEIGHT - 1) >> CB_FX;
    if(x - HALF < 0 || z - HALF < 0 || x + HALF > CB_WX * CB_ONE || z + HALF > CB_WZ * CB_ONE)
        return true;   /* bord du monde */
    for(int yy = y0; yy <= y1; yy++)
        for(int zz = z0; zz <= z1; zz++)
            for(int xx = x0; xx <= x1; xx++)
                if(solid(xx, yy, zz)) return true;
    return false;
}

void cubes_tick(int fwd, int turn, int look, int side, bool jump)
{
    s.yaw = (s.yaw + turn * TURN) & (PLUS_ANGLES - 1);
    s.pitch += look * TURN;
    if(s.pitch > 220) s.pitch = 220;
    if(s.pitch < -220) s.pitch = -220;

    int32_t cy = plus_cos(s.yaw), sy = plus_sin(s.yaw);
    int32_t mvx = (int32_t)(((int64_t)cy * fwd - (int64_t)sy * side) * SPEED >> 14);
    int32_t mvz = (int32_t)(((int64_t)sy * fwd + (int64_t)cy * side) * SPEED >> 14);
    if(!collides(s.x + mvx, s.y, s.z)) s.x += mvx;
    if(!collides(s.x, s.y, s.z + mvz)) s.z += mvz;

    if(jump && s.on_ground) s.vy = JUMP;
    s.vy -= GRAVITY;
    if(s.vy < -16000) s.vy = -16000;
    if(!collides(s.x, s.y + s.vy, s.z)) {
        s.y += s.vy;
        s.on_ground = false;
    }
    else {
        /* Contact : on se pose (ou on se cogne la tête). */
        if(s.vy < 0) {
            s.on_ground = true;
            s.y = ((s.y + 0) >> CB_FX) << CB_FX;
            while(collides(s.x, s.y, s.z) && s.y < CB_WY * CB_ONE) s.y += CB_ONE;
        }
        s.vy = 0;
    }
    if(s.y < -4 * CB_ONE) s.y = (CB_WY - 2) * CB_ONE;   /* tombé hors du monde : on revient */
}

bool cubes_place(void)
{
    int bx, by, bz, nx, ny, nz;
    if(!cubes_target(&bx, &by, &bz, &nx, &ny, &nz)) return false;
    if(ny < 0 || ny >= CB_WY || cubes_get(nx, ny, nz) != CB_AIR) return false;
    set_block(nx, ny, nz, (uint8_t)s.selected);
    if(collides(s.x, s.y, s.z)) {        /* pas dans le joueur */
        set_block(nx, ny, nz, CB_AIR);
        return false;
    }
    s.placed++;
    return true;
}

bool cubes_break(void)
{
    int bx, by, bz, nx, ny, nz;
    if(!cubes_target(&bx, &by, &bz, &nx, &ny, &nz)) return false;
    if(by <= 0) return false;            /* le fond du monde reste en place */
    set_block(bx, by, bz, CB_AIR);
    s.broken++;
    return true;
}

static void cubes_start(void)
{
    if(!palette_ready) make_palette();
    memset(&s, 0, sizeof s);
    cubes_generate();
    /* Départ au milieu, posé sur le sol */
    s.x = (CB_WX / 2) * CB_ONE + CB_ONE / 2;
    s.z = (CB_WZ / 2) * CB_ONE + CB_ONE / 2;
    s.y = (CB_WY - 2) * CB_ONE;
    while(s.y > 0 && !collides(s.x, s.y - CB_ONE / 4, s.z)) s.y -= CB_ONE / 4;
    s.on_ground = true;
    s.yaw = 128;
    s.pitch = -40;
    s.selected = CB_PLANKS;
    s.fast = plus_platform() == PLUS_PLATFORM_CALC;   /* rapide sur la calculatrice */
    s.next_tick = CB_TICK_MS;
}

static void cubes_key(plus_key_t key, bool repeat)
{
    if(repeat) return;
    switch(key) {
    case PLUS_KEY_OK: cubes_place(); break;
    case PLUS_KEY_DEL: cubes_break(); break;
    case PLUS_KEY_TAB_NEXT: s.selected = s.selected % (CB_TYPES - 1) + 1; break;
    case PLUS_KEY_TAB_PREV: s.selected = (s.selected + CB_TYPES - 3) % (CB_TYPES - 1) + 1; break;
    case PLUS_KEY_SHIFT: s.fast = !s.fast; break;
    default: break;
    }
}

static bool cubes_step(uint32_t now)
{
    int fwd = plus_key_down(PLUS_KEY_UP) - plus_key_down(PLUS_KEY_DOWN);
    int turn = plus_key_down(PLUS_KEY_RIGHT) - plus_key_down(PLUS_KEY_LEFT);
    int look = plus_key_down(PLUS_KEY_8) - plus_key_down(PLUS_KEY_2);
    int side = plus_key_down(PLUS_KEY_6) - plus_key_down(PLUS_KEY_4);
    bool jump = plus_key_down(PLUS_KEY_EXE);
    bool moved = false;
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        cubes_tick(fwd, turn, look, side, jump);
        s.next_tick += CB_TICK_MS;
        moved = true;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + CB_TICK_MS;
    return moved && (fwd || turn || look || side || jump || !s.on_ground);
}

/* ===== Dessin ===== */

static void cubes_draw(void)
{
    plus_color_t *fb = plus_gfx_framebuffer();
    int px = s.fast ? 6 : 3;                       /* taille d'un pixel du rendu */
    int rw = PLUS_W / px, rh = VIEW_H / px;
    int y_off = VIEW_Y + (VIEW_H - rh * px) / 2;
    struct camera c = camera();
    int64_t ox = s.x, oy = s.y + EYE, oz = s.z;

    for(int j = 0; j < rh; j++) {
        int32_t sv = (int32_t)((int64_t)(rh - 1 - 2 * j) * FOV / rw);
        for(int i = 0; i < rw; i++) {
            int32_t su = (int32_t)((int64_t)(2 * i - rw + 1) * FOV / rw);
            int32_t dx = c.f[0] + (c.r[0] * su >> 14) + (c.u[0] * sv >> 14);
            int32_t dy = c.f[1] + (c.r[1] * su >> 14) + (c.u[1] * sv >> 14);
            int32_t dz = c.f[2] + (c.r[2] * su >> 14) + (c.u[2] * sv >> 14);
            struct hit h = cast(ox, oy, oz, dx, dy, dz, 64);
            plus_color_t col;
            if(!h.found) {
                int k = 16 + dy / 1024;                /* ciel : plus bleu en haut */
                if(k < 0) k = 0;
                if(k > 31) k = 31;
                col = sky[k];
            }
            else {
                int fog = (int)(h.t >> (CB_FX + 2)) - 1;   /* brume au-delà de 4 blocs, plus dense tous les 4 */
                if(fog < 0) fog = 0;
                if(fog >= FOG_LEVELS) fog = FOG_LEVELS - 1;
                /* Petits motifs : la position du point touché sur la face. */
                int64_t hx = ox + (h.t * dx >> 14), hy = oy + (h.t * dy >> 14), hz = oz + (h.t * dz >> 14);
                int u, v;
                if(h.face == 1) { u = (int)(hz >> 12) & 15; v = (int)(hy >> 12) & 15; }
                else if(h.face == 2) { u = (int)(hx >> 12) & 15; v = (int)(hy >> 12) & 15; }
                else { u = (int)(hx >> 12) & 15; v = (int)(hz >> 12) & 15; }
                int b = cubes_get(h.bx, h.by, h.bz);
                int f = h.face;
                /* Herbe sur le côté : bande verte en haut du bloc */
                if(b == CB_GRASS && (f == 1 || f == 2) && v >= 12) f = 0;
                int dark = ((u >> 2) * 7 + (v >> 2) * 13 + h.bx + h.by * 3 + h.bz * 5) % 3 == 0;
                if(b == CB_PLANKS && (v & 3) == 0) dark = 1;
                if(b == CB_BRICK && ((v & 7) == 0 || ((u + (v >> 3) * 4) & 7) == 0)) dark = 1;
                if(b == CB_GLASS) dark = (u == 0 || v == 0 || u == 15 || v == 15);
                col = palette[b][f][fog][dark];
                /* Contour discret des blocs */
                if(u == 0 || v == 0) col = plus_color_mix(col, PLUS_BLACK, 40);
            }
            plus_color_t *p = fb + (y_off + j * px) * PLUS_W + i * px;
            for(int yy = 0; yy < px; yy++, p += PLUS_W)
                for(int xx = 0; xx < px; xx++) p[xx] = col;
        }
    }
    if(y_off > VIEW_Y) plus_gfx_fill_rect(0, VIEW_Y, PLUS_W, y_off - VIEW_Y, sky[31]);
    if(y_off + rh * px < PLUS_H)
        plus_gfx_fill_rect(0, y_off + rh * px, PLUS_W, PLUS_H - y_off - rh * px, sky[0]);

    /* Viseur */
    int cx = PLUS_W / 2, cy = VIEW_Y + VIEW_H / 2;
    plus_gfx_hline(cx - 5, cx + 5, cy, PLUS_WHITE);
    plus_gfx_vline(cx, cy - 5, cy + 5, PLUS_WHITE);

    /* Barre des blocs : le bloc choisi est encadré. */
    int slot = 22, n = CB_TYPES - 1, bx0 = PLUS_W / 2 - n * slot / 2, by0 = PLUS_H - slot - 4;
    plus_gfx_fill_round_rect(bx0 - 4, by0 - 4, n * slot + 8, slot + 8, 6, PLUS_RGB(20, 24, 40));
    for(int b = 1; b < CB_TYPES; b++) {
        int x = bx0 + (b - 1) * slot;
        plus_gfx_fill_rect(x + 3, by0 + 3, slot - 6, (slot - 6) / 2, block_colors[b][0]);
        plus_gfx_fill_rect(x + 3, by0 + 3 + (slot - 6) / 2, slot - 6, (slot - 6) / 2, block_colors[b][1]);
        if(b == s.selected) {
            plus_gfx_rect(x + 1, by0 + 1, slot - 2, slot - 2, PLUS_WHITE);
            plus_gfx_rect(x, by0, slot, slot, PLUS_WHITE);
        }
    }
    struct plus_text_style st = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_gfx_fill_round_rect(PLUS_W / 2 - 40, by0 - 18, 80, 13, 5, PLUS_RGB(20, 24, 40));
    plus_text_ex(PLUS_W / 2, by0 - 16, &st, PLUS_TR(block_names_fr[s.selected], block_names_en[s.selected]));

    char right[40];
    snprintf(right, sizeof right, PLUS_TR("Posés %ld  Cassés %ld", "Placed %ld  Broken %ld"),
        (long)s.placed, (long)s.broken);
    plus_ui_bar("Cubes", right);
}

static int32_t cubes_score(void) { return s.placed + s.broken; }
static bool cubes_over(void) { return false; }

plus_game_t const game_cubes = {
    .save_id = "CUBES",
    .name_fr = "Cubes", .name_en = "Cubes",
    .help_fr = "Un monde en cubes. ↑↓ avancer, ←→ tourner, 8 2 regarder, 4 6 "
               "pas de côté, EXE sauter. OK pose, DEL casse, TAB change de bloc. "
               "SHIFT : rendu rapide.",
    .help_en = "A world of cubes. ↑↓ move, ←→ turn, 8 2 look, 4 6 strafe, EXE "
               "jump. OK places, DEL breaks, TAB changes block. SHIFT: fast "
               "rendering.",
    .start = cubes_start, .key = cubes_key, .step = cubes_step,
    .draw = cubes_draw, .score = cubes_score, .over = cubes_over,
};
