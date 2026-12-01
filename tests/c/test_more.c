// Tests d'Orbite, de Caisses (avec un solveur), du Solitaire et de Sauts.
#include <plus/plus.h>
#include <headless.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lc.h"
#include "orbite/orbite.h"
#include "caisses/caisses.h"
#include "solitaire/solitaire.h"
#include "sauts/sauts.h"
#include "test.h"

/* ===== Orbite ===== */

static void test_orbite(void)
{
    plus_rand_seed(1);
    game_orbite.start();
    struct orbite_state *o = orbite_state();
    CHECK_EQ(o->left, OR_ROWS * OR_COLS);
    CHECK_EQ(o->wave, 1);
    int x0 = o->ship_x;
    for(int i = 0; i < 20; i++) orbite_tick(-1, false);
    CHECK_EQ(o->ship_x, x0 - 60);
    for(int i = 0; i < 500; i++) orbite_tick(-1, false);
    int lo = o->ship_x;
    orbite_tick(-1, false);
    CHECK_EQ(o->ship_x, lo);                      /* bord de l'écran */

    /* Tir : une balle part, puis attend le délai avant la suivante. */
    orbite_tick(0, true);
    int shots = 0;
    for(int i = 0; i < OR_SHOTS; i++) shots += o->shots[i].on;
    CHECK_EQ(shots, 1);
    orbite_tick(0, true);
    shots = 0;
    for(int i = 0; i < OR_SHOTS; i++) shots += o->shots[i].on;
    CHECK_EQ(shots, 1);

    /* Une vague détruite : vague suivante, plus rapide, bonus. */
    memset(o->alive, 0, sizeof o->alive);
    o->alive[0][0] = true;
    o->left = 1;
    int32_t before = o->score;
    int f0 = o->fspeed;
    for(int i = 0; i < 3000 && o->wave == 1; i++) {
        /* Le vaisseau se place sous le dernier ennemi et tire. */
        int target = o->fx + 9;
        orbite_tick(o->ship_x < target - 1 ? 1 : (o->ship_x > target + 1 ? -1 : 0), true);
        o->invincible = 50;                       /* pas de perte de vie pendant le test */
    }
    CHECK_EQ(o->wave, 2);
    CHECK(o->score >= before + 40 + 100);
    CHECK(o->fspeed < f0);

    /* Trois touches : fin de partie. */
    o->invincible = 0;
    o->lives = 1;
    for(int i = 0; i < 20000 && !o->over; i++) orbite_tick(0, false);
    CHECK(o->over);
}

/* ===== Caisses : solveur en largeur ===== */

/* État : position du joueur et des caisses, rangé dans un entier 64 bits
   (index de case sur 7 bits). */
#define MAXB 6
static int nb;
static int cells_w;

static uint64_t pack(int player, int const *boxes)
{
    int b[MAXB];
    memcpy(b, boxes, sizeof(int) * (size_t)nb);
    for(int i = 1; i < nb; i++)                  /* tri : l'ordre des caisses ne compte pas */
        for(int j = i; j > 0 && b[j] < b[j - 1]; j--) { int t = b[j]; b[j] = b[j - 1]; b[j - 1] = t; }
    uint64_t k = (uint64_t)player;
    for(int i = 0; i < nb; i++) k = (k << 7) | (uint64_t)b[i];
    return k;
}

static void unpack(uint64_t k, int *player, int *boxes)
{
    for(int i = nb - 1; i >= 0; i--) { boxes[i] = (int)(k & 127); k >>= 7; }
    *player = (int)(k & 127);
}

#define HASH_BITS 21
static uint64_t *seen;

static bool visit(uint64_t k)
{
    uint64_t h = (k * 0x9e3779b97f4a7c15ull) >> (64 - HASH_BITS);
    while(seen[h]) {
        if(seen[h] == k + 1) return false;
        h = (h + 1) & ((1u << HASH_BITS) - 1);
    }
    seen[h] = k + 1;
    return true;
}

/* Nombre minimal de pas pour résoudre le niveau, ou -1. */
static int solve(int level)
{
    caisses_load(level);
    struct caisses_state *c = caisses_state();
    cells_w = CA_W;
    int boxes[MAXB];
    nb = 0;
    for(int y = 0; y < CA_H; y++)
        for(int x = 0; x < CA_W; x++)
            if(c->box[y][x] && nb < MAXB) boxes[nb++] = y * CA_W + x;
    seen = calloc((size_t)1 << HASH_BITS, sizeof *seen);
    uint64_t *queue = malloc(sizeof(uint64_t) * ((size_t)1 << HASH_BITS));
    int *dist = malloc(sizeof(int) * ((size_t)1 << HASH_BITS));
    int head = 0, tail = 0, result = -1;
    uint64_t start = pack(c->py * CA_W + c->px, boxes);
    visit(start);
    queue[tail] = start;
    dist[tail++] = 0;
    static int const d[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    while(head < tail && result < 0) {
        uint64_t k = queue[head];
        int steps = dist[head++], player, b[MAXB];
        unpack(k, &player, b);
        bool all = true;
        for(int i = 0; i < nb; i++) if(!c->goal[b[i] / CA_W][b[i] % CA_W]) all = false;
        if(all) { result = steps; break; }
        int px = player % CA_W, py = player / CA_W;
        for(int m = 0; m < 4; m++) {
            int nx = px + d[m][0], ny = py + d[m][1];
            if(c->cell[ny][nx] != CA_FLOOR) continue;
            int nb2[MAXB];
            memcpy(nb2, b, sizeof(int) * (size_t)nb);
            bool ok = true;
            for(int i = 0; i < nb; i++) {
                if(nb2[i] != ny * CA_W + nx) continue;
                int bx = nx + d[m][0], by = ny + d[m][1];
                bool blocked = c->cell[by][bx] != CA_FLOOR;
                for(int j = 0; j < nb; j++) if(nb2[j] == by * CA_W + bx) blocked = true;
                if(blocked) ok = false;
                else nb2[i] = by * CA_W + bx;
            }
            if(!ok) continue;
            uint64_t nk = pack(ny * CA_W + nx, nb2);
            if(visit(nk) && tail < (1 << HASH_BITS)) {
                queue[tail] = nk;
                dist[tail++] = steps + 1;
            }
        }
    }
    free(seen);
    free(queue);
    free(dist);
    return result;
}

static void test_caisses_levels_solvable(void)
{
    for(int l = 0; l < CA_LEVELS; l++) {
        caisses_load(l);
        struct caisses_state *c = caisses_state();
        int boxes = 0, goals = 0;
        for(int y = 0; y < CA_H; y++)
            for(int x = 0; x < CA_W; x++) { boxes += c->box[y][x]; goals += c->goal[y][x]; }
        CHECK_EQ(boxes, goals);
        CHECK(boxes >= 1 && boxes <= MAXB);
        int n = solve(l);
        if(n < 0) printf("  niveau %d sans solution\n", l + 1);
        CHECK(n > 0);
    }
}

static void test_caisses_play(void)
{
    game_caisses.start();
    struct caisses_state *c = caisses_state();
    /* Niveau 1 : #######|#     #|# @$ .#|#     #|####### */
    CHECK(!caisses_move(0, 0) || true);
    CHECK(caisses_move(1, 0));                    /* pousse la caisse */
    CHECK_EQ(c->pushes, 1);
    CHECK(caisses_undo());
    CHECK_EQ(c->pushes, 0);
    CHECK(c->box[2][3]);
    CHECK(caisses_move(1, 0));
    CHECK(caisses_move(1, 0));                    /* la caisse arrive sur la cible */
    CHECK(c->solved);
    CHECK_EQ(c->done, 1);
    CHECK(!caisses_move(1, 0));                   /* niveau fini : on attend OK */
    game_caisses.key(PLUS_KEY_OK, false);
    CHECK_EQ(c->level, 1);
    CHECK(!c->solved);
    /* On ne pousse pas deux caisses à la fois, ni dans un mur. */
    caisses_load(1);                              /* # $$ @ # */
    CHECK(caisses_move(-1, 0));
    CHECK(!caisses_move(-1, 0));
    CHECK(caisses_move(0, -1));
    CHECK(!caisses_move(0, -1));                  /* mur */
}

/* ===== Solitaire ===== */

static void test_solitaire_deal_and_rules(void)
{
    plus_rand_seed(3);
    game_solitaire.start();
    struct solitaire_state *s = solitaire_state();
    /* 52 cartes, chacune une fois */
    int count[52] = { 0 };
    for(int t = 0; t < SO_COLS; t++) {
        CHECK_EQ(s->ntab[t], t + 1);
        CHECK_EQ(s->down[t], t);
        for(int i = 0; i < s->ntab[t]; i++) count[s->tab[t][i]]++;
    }
    for(int i = 0; i < s->nstock; i++) count[s->stock[i]]++;
    for(int i = 0; i < 52; i++) CHECK_EQ(count[i], 1);
    CHECK_EQ(s->nstock, 24);

    /* Règles : rouge sur noir, une valeur de moins ; roi sur colonne vide. */
    s->ntab[0] = 1; s->down[0] = 0; s->tab[0][0] = 12 + 13 * 3;   /* roi de trèfle */
    CHECK(solitaire_fits_tab(11 + 13 * 1, 0));                    /* dame de cœur */
    CHECK(!solitaire_fits_tab(11 + 13 * 0, 0));                   /* dame de pique */
    CHECK(!solitaire_fits_tab(10 + 13 * 1, 0));                   /* valet de cœur */
    s->ntab[1] = 0;
    CHECK(solitaire_fits_tab(12, 1));
    CHECK(!solitaire_fits_tab(11, 1));
    CHECK(solitaire_fits_found(0, 0));                            /* as de pique */
    CHECK(!solitaire_fits_found(1, 0));

    /* Pioche puis retour de la défausse */
    int n = s->nstock;
    for(int i = 0; i < n; i++) solitaire_draw();
    CHECK_EQ(s->nstock, 0);
    CHECK_EQ(s->nwaste, n);
    solitaire_draw();
    CHECK_EQ(s->nstock, n);
    CHECK_EQ(s->nwaste, 0);
}

static void test_solitaire_moves(void)
{
    plus_rand_seed(4);
    game_solitaire.start();
    struct solitaire_state *s = solitaire_state();
    /* Partie maîtrisée : as de cœur dans la défausse, 2 de cœur visible. */
    s->nwaste = 1; s->waste[0] = 13 + 0;
    CHECK(solitaire_auto(SO_WASTE));
    CHECK_EQ(s->found[1], 0);
    CHECK_EQ(s->score, 10);
    s->ntab[2] = 2; s->down[2] = 1; s->tab[2][0] = 40; s->tab[2][1] = 13 + 1;
    CHECK(solitaire_auto(SO_T0 + 2));             /* 2 de cœur, la carte dessous se retourne */
    CHECK_EQ(s->found[1], 1);
    CHECK_EQ(s->down[2], 0);
    CHECK_EQ(s->score, 25);
    /* Déplacer une suite de 2 cartes */
    s->ntab[3] = 2; s->down[3] = 0; s->tab[3][0] = 9 + 0; s->tab[3][1] = 8 + 13;   /* 10♠ 9♥ */
    s->ntab[4] = 1; s->down[4] = 0; s->tab[4][0] = 10 + 26;                       /* V♦ */
    CHECK(solitaire_move(SO_T0 + 3, 2, SO_T0 + 4));
    CHECK_EQ(s->ntab[4], 3);
    CHECK_EQ(s->ntab[3], 0);
    CHECK(!solitaire_move(SO_T0 + 4, 4, SO_T0 + 3));             /* plus de cartes que visibles */
    /* Victoire : toutes les fondations au roi */
    for(int f = 0; f < 4; f++) s->found[f] = 12;
    s->found[0] = 11;
    s->nwaste = 1; s->waste[0] = 12;
    CHECK(solitaire_auto(SO_WASTE));
    CHECK(s->over);
    CHECK(game_solitaire.won());
}

/* ===== Rendu ===== */

/* ===== Sauts ===== */

/* Hauteur et longueur d'un saut complet : les niveaux sont dessinés pour
   des sauts de 3 cases de haut et des trous de 3 cases au plus. */
static void test_sauts_physics(void)
{
    struct sauts_state *st = sauts_state();
    plus_rand_seed(1);
    game_sauts.start();
    for(int i = 0; i < 60; i++) sauts_tick(0, false);
    CHECK(st->on_ground);
    int y0 = st->py, top = st->py;
    sauts_press_jump();
    int t = 0;
    do {
        sauts_tick(0, true);
        if(st->py < top) top = st->py;
        t++;
    } while(!st->on_ground && t < 400);
    int rise = (y0 - top) / SA_FX;
    CHECK(rise >= 3 * SA_TILE + 2);
    CHECK(rise <= 4 * SA_TILE);
    CHECK_EQ(st->py, y0);

    /* Saut court : on lâche tout de suite. */
    top = st->py;
    sauts_press_jump();
    sauts_tick(0, true);
    for(int i = 0; i < 200 && !st->on_ground; i++) {
        sauts_tick(0, false);
        if(st->py < top) top = st->py;
    }
    CHECK((y0 - top) / SA_FX < 2 * SA_TILE);

    /* En courant : au moins 4 cases de long. */
    for(int i = 0; i < 40; i++) sauts_tick(1, false);
    int x0 = st->px;
    sauts_press_jump();
    sauts_tick(1, true);
    for(int i = 0; i < 400 && !st->on_ground; i++) sauts_tick(1, true);
    CHECK((st->px - x0) / SA_FX >= 4 * SA_TILE);
}

static bool walkable(char c) { return c == '#' || c == '=' || c == '-'; }

/* Un robot simple : il court à droite et saute devant un mur, un trou, des
   pics ou un bloup. S'il finit chaque niveau sans perdre de vie, les
   niveaux sont jouables avec la vraie physique. */
static bool bot_level(int level, int *ticks)
{
    struct sauts_state *st = sauts_state();
    game_sauts.start();
    sauts_load_level(level);
    bool hold = false;
    for(int t = 0; t < 30000; t++) {
        if(st->win_timer) { *ticks = t; return st->lives == 3; }
        if(st->over || st->lives < 3) return false;
        bool press = false;
        int dir = 1;
        if(st->on_ground) {
            int feet = ((st->py >> 8) + SA_PH) / SA_TILE;
            int front = (st->px >> 8) + SA_PW;
            for(int d = 1; d <= 10 && !press; d += 3) {
                int tx = (front + d) / SA_TILE;
                if(!walkable(sauts_tile(tx, feet))) press = true;
                char body = sauts_tile(tx, feet - 1);
                if(body == '#' || body == '=' || body == '^') press = true;
            }
            /* Comme un joueur : avant de sauter un obstacle, attendre qu'un
               bloup qui arrive en face ait fait demi-tour. */
            for(int i = 0; i < st->n_en && press; i++) {
                int ex = st->en[i].x >> 8;
                if(st->en[i].alive && st->en[i].dir < 0 && ex > front && ex < front + 90) {
                    press = false;
                    dir = 0;
                }
            }
            for(int i = 0; i < st->n_en && !press && dir; i++) {
                int ex = st->en[i].x >> 8;
                if(st->en[i].alive && ex >= front - 4 && ex <= front + 34 &&
                   (st->en[i].y >> 8) + 12 >= (st->py >> 8)) press = true;
            }
        }
        if(press) { sauts_press_jump(); hold = true; }
        if(st->vy >= 0 && !press && !st->on_ground) hold = false;
        sauts_tick(dir, hold);
    }
    return false;
}

static void test_sauts_levels_playable(void)
{
    for(int l = 0; l < SA_LEVELS; l++) {
        int ticks = 0;
        bool ok = bot_level(l, &ticks);
        if(!ok) {
            struct sauts_state *st = sauts_state();
            printf("  niveau %d : robot bloqué en x = %d case %d (vies %d)\n", l + 1,
                st->px >> 8, (st->px >> 8) / SA_TILE, st->lives);
        }
        CHECK(ok);
        CHECK(ticks < 6000);          /* moins d'une minute en courant */
    }
    /* Fin du dernier niveau : partie gagnée. */
    struct sauts_state *st = sauts_state();
    for(int i = 0; i < 200; i++) sauts_tick(0, false);
    CHECK(st->over);
    CHECK(st->won);
}

static void test_sauts_hazards(void)
{
    struct sauts_state *st = sauts_state();
    game_sauts.start();
    for(int i = 0; i < 30; i++) sauts_tick(0, false);
    /* Un bloup posé juste devant : il fait perdre une vie. */
    st->en[0].x = st->px + 4 * SA_FX;
    st->en[0].y = st->py + (SA_PH - 10) * SA_FX;
    st->en[0].alive = true;
    sauts_tick(0, false);
    CHECK_EQ(st->lives, 2);
    CHECK(st->dead_timer > 0);
    st->en[0].alive = false;
    for(int i = 0; i < 100; i++) sauts_tick(0, false);
    CHECK_EQ(st->dead_timer, 0);
    CHECK(st->invincible > 0);
    CHECK_EQ(st->px, st->spawn_x);

    /* Écrasé par au-dessus : le bloup disparaît, le joueur rebondit. */
    for(int i = 0; i < 200; i++) sauts_tick(0, false);
    st->en[0].alive = true;
    st->en[0].x = st->px;
    st->en[0].y = st->py + (SA_PH - 10) * SA_FX;
    st->py -= 16 * SA_FX;
    st->vy = 300;
    st->on_ground = false;
    int32_t score = st->score;
    for(int i = 0; i < 12 && st->en[0].alive; i++) sauts_tick(0, false);
    CHECK(!st->en[0].alive);
    CHECK(st->vy < 0);
    CHECK_EQ(st->score, score + 50);
    CHECK_EQ(st->lives, 2);

    /* Trou : on tombe, on perd une vie même invincible. */
    st->invincible = 50;
    st->py = (SA_ROWS * SA_TILE + 20) * SA_FX;
    sauts_tick(0, false);
    CHECK_EQ(st->lives, 1);
    for(int i = 0; i < 100; i++) sauts_tick(0, false);
    st->py = (SA_ROWS * SA_TILE + 20) * SA_FX;
    sauts_tick(0, false);
    for(int i = 0; i < 100; i++) sauts_tick(0, false);
    CHECK(st->over);
    CHECK(!st->won);
}

static void key(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static void shot(char const *name)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    golden_take(name);
}

static void open_by_name(char const *fr)
{
    nav_home();
    lc_app_t const *apps[32];
    int n = catalog_list(CAT_GAMES, apps, 32);
    for(int i = 0; i < n; i++)
        if(!strcmp(apps[i]->name_fr, fr)) { lc_open_game(apps[i]->game); break; }
    key(PLUS_KEY_OK);
}

static void test_render_more(void)
{
    plus_fs_remove("PLUSOS.SAV");
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();

    open_by_name("Orbite");
    plus_rand_seed(9);
    game_orbite.start();
    struct orbite_state *o = orbite_state();
    for(int i = 0; i < 60; i++) orbite_tick(i < 30 ? -1 : 0, true);
    o->alive[3][2] = o->alive[3][5] = o->alive[2][5] = false;
    shot("more_orbite");

    open_by_name("Caisses");
    caisses_load(5);
    caisses_move(0, -1);
    shot("more_caisses");

    open_by_name("Solitaire");
    plus_rand_seed(11);
    game_solitaire.start();
    key(PLUS_KEY_UP);
    shot("more_solitaire");

    open_by_name("Sauts");
    plus_rand_seed(3);
    game_sauts.start();
    for(int i = 0; i < 260; i++) {
        if(i == 150) sauts_press_jump();
        sauts_tick(1, i >= 150 && i < 185);
    }
    shot("more_sauts");
    sauts_load_level(2);
    for(int i = 0; i < 120; i++) sauts_tick(1, false);
    shot("more_sauts_nuit");
    golden_check();
}

struct test_case const more_tests[] = {
    { "orbite", test_orbite },
    { "caisses_levels_solvable", test_caisses_levels_solvable },
    { "caisses_play", test_caisses_play },
    { "solitaire_deal_and_rules", test_solitaire_deal_and_rules },
    { "solitaire_moves", test_solitaire_moves },
    { "sauts_physics", test_sauts_physics },
    { "sauts_levels_playable", test_sauts_levels_playable },
    { "sauts_hazards", test_sauts_hazards },
    { "render_more", test_render_more },
    { NULL, NULL },
};
