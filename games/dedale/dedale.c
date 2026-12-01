// Dédale (PlusOS) : labyrinthe en 3D vu à la première personne.
//
// Chaque niveau est un labyrinthe généré au hasard. Ramasse les cristaux et
// trouve le portail avant la fin du temps. ↑ ↓ : avancer, reculer.
// ← → : tourner. 4 6 : pas de côté. OK : carte.
//
// Rendu par lancer de rayons (une colonne de 2 pixels par rayon), entièrement
// en virgule fixe : la calculatrice n'a pas d'unité de calcul flottant.
#include "dedale.h"
#include <plus/fixed.h>
#include <stdio.h>
#include <string.h>

#define VIEW_Y PLUS_UI_BAR_H
#define VIEW_H (PLUS_H - VIEW_Y)
#define NCOL (PLUS_W / 2)
#define PLANE 10813                  /* 0,66 en Q14 : champ de vision d'environ 66° */
#define TEX 16
#define SHADES 8
#define SPEED 2300                   /* déplacement par étape (Q16) : 3,5 cases/s */
#define TURN 4                       /* rotation par étape (sur 1024) */
#define RADIUS 13107                 /* rayon du joueur : 0,2 case */
#define KEY_COLOR 0xf81f             /* couleur transparente des sprites */

static struct dedale_state s;
static plus_color_t walls[3][SHADES][TEX * TEX];
static plus_color_t crystal_tex[TEX * TEX], portal_tex[TEX * TEX];
static int32_t zbuf[NCOL];
static bool textures_ready;

struct dedale_state *dedale_state(void) { return &s; }

/* ===== Textures (dessins originaux, générés au premier lancement) ===== */

static uint32_t tex_seed;

static int noise(int range)
{
    tex_seed = tex_seed * 1103515245u + 12345u;
    return (int)((tex_seed >> 16) % (uint32_t)range);
}

static plus_color_t shade(plus_color_t c, int level)
{
    return plus_color_mix(c, PLUS_RGB(8, 8, 20), level * 30);
}

static void make_textures(void)
{
    tex_seed = 77;
    plus_color_t base[3][TEX * TEX];
    for(int y = 0; y < TEX; y++) {
        for(int x = 0; x < TEX; x++) {
            int i = y * TEX + x, n = noise(24);
            /* Pierre : gros blocs aux joints sombres */
            bool joint = (y % 8 == 0) || ((x + (y / 8) * 4) % 8 == 0);
            base[0][i] = joint ? PLUS_RGB(70, 72, 84)
                               : PLUS_RGB(120 + n, 122 + n, 134 + n);
            /* Briques : rangées décalées, joints clairs */
            bool mortar = (y % 4 == 0) || ((x + ((y / 4) % 2) * 4) % 8 == 0);
            base[1][i] = mortar ? PLUS_RGB(196, 186, 168)
                                : PLUS_RGB(160 + n, 70 + n / 2, 52 + n / 3);
            /* Pierre moussue : taches vertes */
            bool moss = noise(5) == 0 || (y > 10 && noise(3) == 0);
            base[2][i] = joint ? PLUS_RGB(60, 70, 60)
                       : moss ? PLUS_RGB(70 + n, 130 + n, 70)
                              : PLUS_RGB(110 + n, 118 + n, 112 + n);
        }
    }
    for(int t = 0; t < 3; t++)
        for(int l = 0; l < SHADES; l++)
            for(int i = 0; i < TEX * TEX; i++)
                walls[t][l][i] = shade(base[t][i], l);

    /* Cristal : losange cyan avec reflets ; portail : arche lumineuse */
    for(int y = 0; y < TEX; y++) {
        for(int x = 0; x < TEX; x++) {
            int dx = x < 8 ? 7 - x : x - 8, dy = y < 8 ? 7 - y : y - 8;
            int i = y * TEX + x;
            if(dx + dy * 2 / 3 < 6 && y > 1 && y < 15)
                crystal_tex[i] = (x + y) % 5 == 0 ? PLUS_WHITE
                               : (x < 8 ? PLUS_RGB(120, 240, 255) : PLUS_RGB(40, 170, 230));
            else
                crystal_tex[i] = KEY_COLOR;

            int r2 = (x - 8) * (x - 8) + (y - 9) * (y - 9);
            bool arch = y >= 3 && x >= 2 && x <= 13 && (y > 8 || r2 <= 36);
            bool inner = y >= 5 && x >= 4 && x <= 11 && (y > 8 || r2 <= 16);
            portal_tex[i] = !arch ? KEY_COLOR
                          : inner ? ((x + y) % 3 ? PLUS_RGB(180, 90, 255) : PLUS_RGB(240, 200, 255))
                                  : PLUS_RGB(90, 40, 160);
        }
    }
    textures_ready = true;
}

/* ===== Génération du labyrinthe ===== */

static void carve(int n)
{
    /* Parcours en profondeur avec une pile : chaque case est atteinte une
       fois, le labyrinthe est donc parfait (un seul chemin), puis on ouvre
       quelques murs pour créer des boucles. */
    static int16_t stack[DD_MAX * DD_MAX];
    int top = 0;
    for(int y = 0; y < n; y++)
        for(int x = 0; x < n; x++) {
            int r = (int)plus_rand_range(10);
            s.map[y][x] = (uint8_t)(r < 7 ? 1 : r < 9 ? 2 : 3);
        }
    s.map[1][1] = 0;
    stack[top++] = (int16_t)(1 * DD_MAX + 1);
    static int const dirs[4][2] = { {2, 0}, {-2, 0}, {0, 2}, {0, -2} };
    while(top > 0) {
        int c = stack[top - 1], cx = c % DD_MAX, cy = c / DD_MAX;
        int options[4], k = 0;
        for(int d = 0; d < 4; d++) {
            int nx = cx + dirs[d][0], ny = cy + dirs[d][1];
            if(nx > 0 && ny > 0 && nx < n - 1 && ny < n - 1 && s.map[ny][nx]) options[k++] = d;
        }
        if(k == 0) { top--; continue; }
        int d = options[plus_rand_range((uint32_t)k)];
        int nx = cx + dirs[d][0], ny = cy + dirs[d][1];
        s.map[cy + dirs[d][1] / 2][cx + dirs[d][0] / 2] = 0;
        s.map[ny][nx] = 0;
        stack[top++] = (int16_t)(ny * DD_MAX + nx);
    }
    /* Quelques boucles */
    for(int i = 0; i < n * n / 30; i++) {
        int x = 1 + (int)plus_rand_range((uint32_t)(n - 2));
        int y = 1 + (int)plus_rand_range((uint32_t)(n - 2));
        if(!s.map[y][x]) continue;
        bool horiz = !s.map[y][x - 1] && !s.map[y][x + 1] && s.map[y - 1][x] && s.map[y + 1][x];
        bool vert = !s.map[y - 1][x] && !s.map[y + 1][x] && s.map[y][x - 1] && s.map[y][x + 1];
        if(horiz || vert) s.map[y][x] = 0;
    }
}

/* Distances depuis le départ (parcours en largeur). -1 : mur ou hors d'atteinte. */
static void distances(int16_t dist[DD_MAX][DD_MAX])
{
    static int16_t queue[DD_MAX * DD_MAX];
    for(int y = 0; y < DD_MAX; y++)
        for(int x = 0; x < DD_MAX; x++) dist[y][x] = -1;
    int head = 0, tail = 0;
    dist[1][1] = 0;
    queue[tail++] = (int16_t)(1 * DD_MAX + 1);
    while(head < tail) {
        int c = queue[head++], cx = c % DD_MAX, cy = c / DD_MAX;
        static int const d4[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
        for(int d = 0; d < 4; d++) {
            int nx = cx + d4[d][0], ny = cy + d4[d][1];
            if(nx < 0 || ny < 0 || nx >= s.size || ny >= s.size) continue;
            if(s.map[ny][nx] || dist[ny][nx] >= 0) continue;
            dist[ny][nx] = (int16_t)(dist[cy][cx] + 1);
            queue[tail++] = (int16_t)(ny * DD_MAX + nx);
        }
    }
}

int dedale_reachable(void)
{
    static int16_t dist[DD_MAX][DD_MAX];
    distances(dist);
    int n = 0;
    for(int y = 0; y < s.size; y++)
        for(int x = 0; x < s.size; x++) n += dist[y][x] >= 0;
    return n;
}

void dedale_build_level(int level)
{
    int n = 9 + 4 * (level - 1);
    if(n > DD_MAX) n = DD_MAX;
    memset(s.map, 1, sizeof s.map);
    memset(s.seen, 0, sizeof s.seen);
    s.size = n;
    s.level = level;
    carve(n);

    /* Départ au coin, regard vers un couloir ouvert */
    s.px = s.py = DD_ONE + DD_ONE / 2;
    s.angle = !s.map[1][2] ? 0 : 256;

    /* Portail : la case la plus éloignée du départ */
    static int16_t dist[DD_MAX][DD_MAX];
    distances(dist);
    int best = 0, bx = 1, by = 1;
    for(int y = 0; y < n; y++)
        for(int x = 0; x < n; x++)
            if(dist[y][x] > best) { best = dist[y][x]; bx = x; by = y; }
    s.exit_x = bx * DD_ONE + DD_ONE / 2;
    s.exit_y = by * DD_ONE + DD_ONE / 2;

    /* Cristaux sur des cases libres, loin du départ */
    s.ncrystals = 4 + level;
    if(s.ncrystals > DD_CRYSTALS_MAX) s.ncrystals = DD_CRYSTALS_MAX;
    for(int i = 0; i < s.ncrystals; i++) {
        for(int tries = 0; tries < 200; tries++) {
            int x = (int)plus_rand_range((uint32_t)n), y = (int)plus_rand_range((uint32_t)n);
            if(dist[y][x] < 3 || (x == bx && y == by)) continue;
            bool used = false;
            for(int j = 0; j < i; j++)
                if(s.crystals[j].x >> DD_FX == x && s.crystals[j].y >> DD_FX == y) used = true;
            if(used) continue;
            s.crystals[i].x = x * DD_ONE + DD_ONE / 2;
            s.crystals[i].y = y * DD_ONE + DD_ONE / 2;
            s.crystals[i].taken = false;
            break;
        }
    }
    s.time_limit = (uint32_t)(60 + n * 4) * 1000;
    s.level_start = s.now_ms;
}

/* ===== Lancer de rayons ===== */

struct hit { int32_t perp; int side, mx, my; };

static struct hit cast_ray(int32_t rdx, int32_t rdy, bool mark)
{
    struct hit h;
    int mx = s.px >> DD_FX, my = s.py >> DD_FX;
    int64_t ddx = rdx ? ((int64_t)1 << 30) / (rdx < 0 ? -rdx : rdx) : ((int64_t)1 << 40);
    int64_t ddy = rdy ? ((int64_t)1 << 30) / (rdy < 0 ? -rdy : rdy) : ((int64_t)1 << 40);
    int stepx = rdx < 0 ? -1 : 1, stepy = rdy < 0 ? -1 : 1;
    int64_t fx = rdx < 0 ? s.px - ((int64_t)mx << DD_FX) : ((int64_t)(mx + 1) << DD_FX) - s.px;
    int64_t fy = rdy < 0 ? s.py - ((int64_t)my << DD_FX) : ((int64_t)(my + 1) << DD_FX) - s.py;
    int64_t sdx = fx * ddx >> DD_FX, sdy = fy * ddy >> DD_FX;
    int side = 0;
    for(int i = 0; i < 4 * DD_MAX; i++) {
        if(sdx < sdy) { sdx += ddx; mx += stepx; side = 0; }
        else { sdy += ddy; my += stepy; side = 1; }
        if(mx < 0 || my < 0 || mx >= s.size || my >= s.size) break;
        if(mark) s.seen[my][mx] = true;
        if(s.map[my][mx]) break;
    }
    int64_t perp = side == 0 ? sdx - ddx : sdy - ddy;
    if(perp < 512) perp = 512;
    if(perp > ((int64_t)64 << DD_FX)) perp = (int64_t)64 << DD_FX;
    h.perp = (int32_t)perp;
    h.side = side;
    h.mx = mx;
    h.my = my;
    return h;
}

int32_t dedale_cast(int dangle)
{
    int a = s.angle + dangle;
    return cast_ray(plus_cos(a), plus_sin(a), false).perp;
}

/* ===== Déplacements ===== */

static bool solid_at(int32_t x, int32_t y)
{
    int cx = x >> DD_FX, cy = y >> DD_FX;
    if(cx < 0 || cy < 0 || cx >= s.size || cy >= s.size) return true;
    return s.map[cy][cx] != 0;
}

static bool blocked(int32_t x, int32_t y)
{
    return solid_at(x - RADIUS, y - RADIUS) || solid_at(x + RADIUS, y - RADIUS) ||
           solid_at(x - RADIUS, y + RADIUS) || solid_at(x + RADIUS, y + RADIUS);
}

void dedale_tick(int fwd, int turn, int side)
{
    if(s.over) return;
    s.angle = (s.angle + turn * TURN) & (PLUS_ANGLES - 1);
    int32_t dx = plus_cos(s.angle), dy = plus_sin(s.angle);
    int32_t mvx = (int32_t)(((int64_t)dx * fwd - (int64_t)dy * side) * SPEED >> 14);
    int32_t mvy = (int32_t)(((int64_t)dy * fwd + (int64_t)dx * side) * SPEED >> 14);
    /* Glisse le long des murs : chaque axe séparément. */
    if(!blocked(s.px + mvx, s.py)) s.px += mvx;
    if(!blocked(s.px, s.py + mvy)) s.py += mvy;
    s.seen[s.py >> DD_FX][s.px >> DD_FX] = true;

    for(int i = 0; i < s.ncrystals; i++) {
        struct dd_sprite *c = &s.crystals[i];
        if(c->taken) continue;
        int32_t ex = c->x - s.px, ey = c->y - s.py;
        if(ex < 29491 && ex > -29491 && ey < 29491 && ey > -29491) {   /* 0,45 case */
            c->taken = true;
            s.score += 50;
        }
    }
    int32_t ex = s.exit_x - s.px, ey = s.exit_y - s.py;
    if(ex < 32768 && ex > -32768 && ey < 32768 && ey > -32768) {
        uint32_t used = s.now_ms - s.level_start;
        int bonus = used < s.time_limit ? (int)((s.time_limit - used) / 1000) * 5 : 0;
        s.score += 500 + bonus;
        dedale_build_level(s.level + 1);
    }
}

static void dedale_start(void)
{
    if(!textures_ready) make_textures();
    memset(&s, 0, sizeof s);
    dedale_build_level(1);
    s.next_tick = DD_TICK_MS;
}

static void dedale_key(plus_key_t key, bool repeat)
{
    if(!repeat && (key == PLUS_KEY_OK || key == PLUS_KEY_EXE)) s.show_map = !s.show_map;
}

static bool dedale_step(uint32_t now)
{
    s.now_ms = now;
    int fwd = (plus_key_down(PLUS_KEY_UP) || plus_key_down(PLUS_KEY_8)) -
              (plus_key_down(PLUS_KEY_DOWN) || plus_key_down(PLUS_KEY_2));
    int turn = plus_key_down(PLUS_KEY_RIGHT) - plus_key_down(PLUS_KEY_LEFT);
    int side = plus_key_down(PLUS_KEY_6) - plus_key_down(PLUS_KEY_4);
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        dedale_tick(fwd, turn, side);
        s.next_tick += DD_TICK_MS;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + DD_TICK_MS;
    if(now - s.level_start > s.time_limit) s.over = true;
    return true;   /* le temps et les cristaux s'animent sans cesse */
}

/* ===== Dessin ===== */

static void draw_sprite(int32_t sx, int32_t sy, plus_color_t const *tex, int scale_pct,
    int lift, int32_t dirx, int32_t diry, int32_t plx, int32_t ply, plus_color_t *fb)
{
    int64_t rx = sx - s.px, ry = sy - s.py;               /* Q16 */
    int64_t det = (int64_t)plx * diry - (int64_t)dirx * ply;   /* Q28 */
    if(det == 0) return;
    int64_t tx = (((int64_t)diry * rx - (int64_t)dirx * ry) << 14) / det;   /* Q16 */
    int64_t ty = (((int64_t)-ply * rx + (int64_t)plx * ry) << 14) / det;
    if(ty < 13107) return;                                /* trop près ou derrière */
    int screen = NCOL / 2 + (int)((NCOL / 2) * tx / ty);
    int size = (int)(((int64_t)VIEW_H << 16) / ty) * scale_pct / 100;
    if(size < 2) return;
    int w = size / 2;                                     /* en colonnes de 2 px */
    int c0 = screen - w / 2;
    int top = VIEW_Y + VIEW_H / 2 - size / 2 + (int)(((int64_t)VIEW_H << 16) / ty) * lift / 100;
    for(int c = c0 < 0 ? 0 : c0; c < c0 + w && c < NCOL; c++) {
        if(ty >= zbuf[c]) continue;
        int texx = (c - c0) * TEX / w;
        for(int y = top < VIEW_Y ? VIEW_Y : top; y < top + size && y < PLUS_H; y++) {
            plus_color_t px = tex[((y - top) * TEX / size) * TEX + texx];
            if(px == KEY_COLOR) continue;
            fb[y * PLUS_W + 2 * c] = px;
            fb[y * PLUS_W + 2 * c + 1] = px;
        }
    }
}

static void draw_map(void)
{
    int cell = s.size <= 17 ? 4 : 3;
    int w = s.size * cell, x0 = PLUS_SAFE_X + PLUS_SAFE_W - w - 6, y0 = VIEW_Y + 6;
    plus_gfx_fill_round_rect(x0 - 3, y0 - 3, w + 6, w + 6, 4, PLUS_RGB(10, 12, 24));
    for(int y = 0; y < s.size; y++)
        for(int x = 0; x < s.size; x++) {
            if(!s.seen[y][x]) continue;
            plus_gfx_fill_rect(x0 + x * cell, y0 + y * cell, cell, cell,
                s.map[y][x] ? PLUS_RGB(110, 120, 150) : PLUS_RGB(40, 46, 70));
        }
    for(int i = 0; i < s.ncrystals; i++)
        if(!s.crystals[i].taken && s.seen[s.crystals[i].y >> DD_FX][s.crystals[i].x >> DD_FX])
            plus_gfx_fill_rect(x0 + (s.crystals[i].x >> DD_FX) * cell + 1,
                y0 + (s.crystals[i].y >> DD_FX) * cell + 1, cell - 2 > 0 ? cell - 2 : 1,
                cell - 2 > 0 ? cell - 2 : 1, PLUS_RGB(120, 240, 255));
    if(s.seen[s.exit_y >> DD_FX][s.exit_x >> DD_FX])
        plus_gfx_fill_rect(x0 + (s.exit_x >> DD_FX) * cell, y0 + (s.exit_y >> DD_FX) * cell,
            cell, cell, PLUS_RGB(180, 90, 255));
    int pxl = x0 + (int)((int64_t)s.px * cell >> DD_FX), pyl = y0 + (int)((int64_t)s.py * cell >> DD_FX);
    plus_gfx_fill_rect(pxl - 1, pyl - 1, 3, 3, PLUS_RGB(255, 220, 80));
    plus_gfx_line(pxl, pyl, pxl + plus_cos(s.angle) * 5 / PLUS_Q14,
        pyl + plus_sin(s.angle) * 5 / PLUS_Q14, PLUS_RGB(255, 220, 80));
}

static void dedale_draw(void)
{
    plus_color_t *fb = plus_gfx_framebuffer();
    /* Plafond et sol en dégradé vers l'horizon (brume) */
    int mid = VIEW_Y + VIEW_H / 2;
    plus_gfx_gradient_v(0, VIEW_Y, PLUS_W, mid - VIEW_Y, PLUS_RGB(34, 36, 60), PLUS_RGB(12, 12, 24));
    plus_gfx_gradient_v(0, mid, PLUS_W, PLUS_H - mid, PLUS_RGB(14, 12, 18), PLUS_RGB(70, 60, 50));

    int32_t dirx = plus_cos(s.angle), diry = plus_sin(s.angle);
    int32_t plx = -(int32_t)((int64_t)diry * PLANE >> 14), ply = (int32_t)((int64_t)dirx * PLANE >> 14);

    for(int col = 0; col < NCOL; col++) {
        int32_t cam = (2 * col * PLUS_Q14) / NCOL - PLUS_Q14;
        int32_t rdx = dirx + (int32_t)((int64_t)plx * cam >> 14);
        int32_t rdy = diry + (int32_t)((int64_t)ply * cam >> 14);
        struct hit h = cast_ray(rdx, rdy, true);
        zbuf[col] = h.perp;

        int lineh = (int)(((int64_t)VIEW_H << 16) / h.perp);
        int y0 = mid - lineh / 2, y1 = y0 + lineh;
        int32_t wall = h.side == 0 ? s.py + (int32_t)((int64_t)h.perp * rdy >> 14)
                                   : s.px + (int32_t)((int64_t)h.perp * rdx >> 14);
        int texx = (wall & (DD_ONE - 1)) >> (DD_FX - 4);
        if((h.side == 0 && rdx > 0) || (h.side == 1 && rdy < 0)) texx = TEX - 1 - texx;
        int type = (h.mx >= 0 && h.my >= 0 && h.mx < s.size && h.my < s.size)
                   ? s.map[h.my][h.mx] : 1;
        if(type < 1 || type > 3) type = 1;
        int level = h.perp >> (DD_FX - 1);             /* une nuance par demi-case */
        if(h.side) level++;                              /* faces y plus sombres */
        if(level >= SHADES) level = SHADES - 1;
        plus_color_t const *tex = walls[type - 1][level];

        int32_t step = (TEX << 16) / (lineh > 0 ? lineh : 1);
        int ys = y0 < VIEW_Y ? VIEW_Y : y0, ye = y1 > PLUS_H ? PLUS_H : y1;
        int32_t tpos = (ys - y0) * step;
        plus_color_t *p = fb + ys * PLUS_W + 2 * col;
        for(int y = ys; y < ye; y++, p += PLUS_W, tpos += step) {
            plus_color_t c = tex[((tpos >> 16) & (TEX - 1)) * TEX + texx];
            p[0] = c;
            p[1] = c;
        }
    }

    /* Sprites, du plus loin au plus proche */
    struct item { int32_t x, y, d2; bool portal; } list[DD_CRYSTALS_MAX + 1];
    int n = 0;
    for(int i = 0; i < s.ncrystals; i++)
        if(!s.crystals[i].taken) {
            list[n].x = s.crystals[i].x; list[n].y = s.crystals[i].y; list[n].portal = false; n++;
        }
    list[n].x = s.exit_x; list[n].y = s.exit_y; list[n].portal = true; n++;
    for(int i = 0; i < n; i++) {
        int32_t dx = (list[i].x - s.px) >> 8, dy = (list[i].y - s.py) >> 8;
        list[i].d2 = dx * dx + dy * dy;
    }
    for(int i = 1; i < n; i++)
        for(int j = i; j > 0 && list[j].d2 > list[j - 1].d2; j--) {
            struct item t = list[j]; list[j] = list[j - 1]; list[j - 1] = t;
        }
    int bob = (int)((s.now_ms / 60) % 20);
    bob = bob < 10 ? bob : 20 - bob;
    for(int i = 0; i < n; i++) {
        if(list[i].portal)
            draw_sprite(list[i].x, list[i].y, portal_tex, 100, 0, dirx, diry, plx, ply, fb);
        else
            draw_sprite(list[i].x, list[i].y, crystal_tex, 40, 25 + bob, dirx, diry, plx, ply, fb);
    }

    if(s.show_map) draw_map();

    /* Informations en bas de l'écran */
    game_hud("Dédale", s.score);
    uint32_t used = s.now_ms - s.level_start;
    uint32_t left = used < s.time_limit ? (s.time_limit - used) / 1000 : 0;
    int got = 0;
    for(int i = 0; i < s.ncrystals; i++) got += s.crystals[i].taken;
    char info[64];
    snprintf(info, sizeof info, PLUS_TR("Niveau %d   Cristaux %d/%d   %lu:%02lu",
                                        "Level %d   Crystals %d/%d   %lu:%02lu"),
        s.level, got, s.ncrystals, (unsigned long)(left / 60), (unsigned long)(left % 60));
    int tw = plus_text_width(info) + 16;
    plus_gfx_fill_round_rect(PLUS_SAFE_X + 4, PLUS_H - 20, tw, 15, 6, PLUS_RGB(10, 12, 24));
    plus_text(PLUS_SAFE_X + 12, PLUS_H - 17, left < 15 ? PLUS_RGB(255, 120, 120)
                                                       : PLUS_RGB(220, 226, 250), info);
}

static int32_t dedale_score(void) { return s.score; }
static bool dedale_over(void) { return s.over; }

plus_game_t const game_dedale = {
    .save_id = "DEDALE",
    .name_fr = "Dédale", .name_en = "Maze",
    .help_fr = "Labyrinthe en 3D. ↑ ↓ avancer, ← → tourner, 4 6 pas de côté, "
               "OK carte. Ramasse les cristaux et trouve le portail violet "
               "avant la fin du temps.",
    .help_en = "3D maze. ↑ ↓ move, ← → turn, 4 6 strafe, OK map. Collect the "
               "crystals and find the purple portal before time runs out.",
    .start = dedale_start, .key = dedale_key, .step = dedale_step,
    .draw = dedale_draw, .score = dedale_score, .over = dedale_over,
};
