// Tests des jeux 3D : Dédale (labyrinthe) et Cubes (monde en cubes).
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "lc.h"
#include "dedale/dedale.h"
#include "cubes/cubes.h"
#include "test.h"

static void test_fixed_trig(void)
{
    CHECK_EQ(plus_sin(0), 0);
    CHECK_EQ(plus_sin(256), PLUS_Q14);
    CHECK_EQ(plus_cos(0), PLUS_Q14);
    CHECK_EQ(plus_cos(512), -PLUS_Q14);
    CHECK_EQ(plus_sin(768), -PLUS_Q14);
    CHECK_EQ(plus_sin(1024 + 100), plus_sin(100));        /* périodique */
    CHECK_EQ(plus_sin(-100), -plus_sin(100));
    /* sin² + cos² ≈ 1 partout */
    for(int a = 0; a < 1024; a += 37) {
        int64_t s = plus_sin(a), c = plus_cos(a);
        int64_t n = s * s + c * c, one = (int64_t)PLUS_Q14 * PLUS_Q14;
        CHECK(n > one - one / 500 && n < one + one / 500);
    }
}

/* ===== Dédale ===== */

static void test_maze_generation(void)
{
    for(uint32_t seed = 1; seed <= 5; seed++) {
        plus_rand_seed(seed);
        game_dedale.start();
        struct dedale_state *d = dedale_state();
        CHECK_EQ(d->size, 9);
        /* Bords fermés */
        for(int i = 0; i < d->size; i++) {
            CHECK(d->map[0][i] && d->map[d->size - 1][i]);
            CHECK(d->map[i][0] && d->map[i][d->size - 1]);
        }
        /* Toutes les cases libres sont atteignables depuis le départ. */
        int free_cells = 0;
        for(int y = 0; y < d->size; y++)
            for(int x = 0; x < d->size; x++) free_cells += !d->map[y][x];
        CHECK_EQ(dedale_reachable(), free_cells);
        /* Portail et cristaux sur des cases libres */
        CHECK(!d->map[d->exit_y >> DD_FX][d->exit_x >> DD_FX]);
        CHECK(d->exit_x != d->px || d->exit_y != d->py);
        CHECK_EQ(d->ncrystals, 5);
        for(int i = 0; i < d->ncrystals; i++)
            CHECK(!d->map[d->crystals[i].y >> DD_FX][d->crystals[i].x >> DD_FX]);
    }
    /* Les niveaux suivants sont plus grands, jusqu'à la taille maximale. */
    dedale_build_level(3);
    CHECK_EQ(dedale_state()->size, 17);
    dedale_build_level(20);
    CHECK_EQ(dedale_state()->size, DD_MAX);
}

static void test_maze_raycast_and_walls(void)
{
    plus_rand_seed(7);
    game_dedale.start();
    struct dedale_state *d = dedale_state();
    /* Couloir maîtrisé : tout est mur sauf une ligne de 5 cases. */
    memset(d->map, 1, sizeof d->map);
    for(int x = 1; x <= 5; x++) d->map[1][x] = 0;
    d->ncrystals = 0;
    d->exit_x = d->exit_y = 20 * DD_ONE;
    d->px = DD_ONE + DD_ONE / 2;
    d->py = DD_ONE + DD_ONE / 2;
    d->angle = 0;                                  /* regard vers +x */
    /* Mur à x = 6 : distance 4,5 cases */
    int32_t dist = dedale_cast(0);
    CHECK(dist > 4 * DD_ONE + DD_ONE / 2 - 600 && dist < 4 * DD_ONE + DD_ONE / 2 + 600);
    /* Vers le bas (+y), mur tout de suite : 0,5 case */
    d->angle = 256;
    dist = dedale_cast(0);
    CHECK(dist > DD_ONE / 2 - 600 && dist < DD_ONE / 2 + 600);

    /* On avance contre le mur : on s'arrête avant, sans le traverser. */
    d->angle = 0;
    for(int i = 0; i < 400; i++) dedale_tick(1, 0, 0);
    CHECK(d->px < 6 * DD_ONE);
    CHECK(d->px > 5 * DD_ONE);
    CHECK_EQ(d->py >> DD_FX, 1);
    /* Tourner fait un tour complet en revenant au même angle */
    int a = d->angle;
    for(int i = 0; i < 256; i++) dedale_tick(0, 1, 0);
    CHECK_EQ(d->angle, a);
}

static void test_maze_crystals_and_portal(void)
{
    plus_rand_seed(8);
    game_dedale.start();
    struct dedale_state *d = dedale_state();
    memset(d->map, 1, sizeof d->map);
    for(int x = 1; x <= 7; x++) d->map[1][x] = 0;
    d->px = d->py = DD_ONE + DD_ONE / 2;
    d->angle = 0;
    d->ncrystals = 1;
    d->crystals[0].x = 3 * DD_ONE + DD_ONE / 2;
    d->crystals[0].y = DD_ONE + DD_ONE / 2;
    d->crystals[0].taken = false;
    d->exit_x = 6 * DD_ONE + DD_ONE / 2;
    d->exit_y = DD_ONE + DD_ONE / 2;
    for(int i = 0; i < 400 && d->level == 1; i++) dedale_tick(1, 0, 0);
    CHECK(d->crystals[0].taken || d->level == 2);
    CHECK(d->score >= 550);                        /* cristal + sortie */
    CHECK_EQ(d->level, 2);                         /* niveau suivant */
    CHECK_EQ(d->size, 13);
}

static void test_maze_time_limit(void)
{
    plus_rand_seed(9);
    game_dedale.start();
    CHECK(!game_dedale.over());
    game_dedale.step(dedale_state()->time_limit + 1000);
    CHECK(game_dedale.over());
}

/* ===== Cubes ===== */

static void test_cubes_world(void)
{
    plus_rand_seed(10);
    game_cubes.start();
    struct cubes_state *c = cubes_state();
    /* Le sol existe partout, le fond est de la pierre, le ciel est vide. */
    for(int z = 0; z < CB_WZ; z += 5)
        for(int x = 0; x < CB_WX; x += 5) {
            CHECK_EQ(cubes_get(x, 0, z), CB_STONE);
            CHECK_EQ(cubes_get(x, CB_WY - 1, z), CB_AIR);
        }
    CHECK_EQ(cubes_get(-1, 5, 5), CB_AIR);        /* hors du monde : vide */
    CHECK_EQ(cubes_get(5, -1, 5), CB_STONE);      /* sous le monde : plein */
    /* Le joueur démarre posé, sans être dans un bloc. */
    CHECK(c->on_ground);
    int fx = c->x >> CB_FX, fz = c->z >> CB_FX, fy = c->y >> CB_FX;
    CHECK_EQ(cubes_get(fx, fy, fz), CB_AIR);
    CHECK(cubes_get(fx, fy - 1, fz) != CB_AIR);
}

static void test_cubes_physics(void)
{
    plus_rand_seed(11);
    game_cubes.start();
    struct cubes_state *c = cubes_state();
    /* Monde plat maîtrisé : sol à y = 3 partout. */
    memset(c->blocks, 0, sizeof c->blocks);
    for(int z = 0; z < CB_WZ; z++)
        for(int x = 0; x < CB_WX; x++)
            for(int y = 0; y <= 3; y++) c->blocks[y][z][x] = CB_STONE;
    c->x = 10 * CB_ONE + CB_ONE / 2;
    c->z = 10 * CB_ONE + CB_ONE / 2;
    c->y = 8 * CB_ONE;
    c->vy = 0;
    c->on_ground = false;
    /* Chute jusqu'au sol */
    for(int i = 0; i < 300; i++) cubes_tick(0, 0, 0, 0, false);
    CHECK(c->on_ground);
    CHECK_EQ(c->y, 4 * CB_ONE);
    /* Saut : on monte puis on retombe au même niveau */
    cubes_tick(0, 0, 0, 0, true);
    int32_t top = c->y;
    for(int i = 0; i < 10; i++) cubes_tick(0, 0, 0, 0, false);
    CHECK(c->y > top);
    for(int i = 0; i < 300; i++) cubes_tick(0, 0, 0, 0, false);
    CHECK_EQ(c->y, 4 * CB_ONE);
    /* Mur de 2 blocs : on ne le traverse pas */
    for(int z = 0; z < CB_WZ; z++) { c->blocks[4][z][14] = CB_BRICK; c->blocks[5][z][14] = CB_BRICK; }
    c->yaw = 0;
    for(int i = 0; i < 400; i++) cubes_tick(1, 0, 0, 0, false);
    CHECK(c->x < 14 * CB_ONE);
    CHECK(c->x > 13 * CB_ONE);
}

static void test_cubes_place_and_break(void)
{
    plus_rand_seed(12);
    game_cubes.start();
    struct cubes_state *c = cubes_state();
    memset(c->blocks, 0, sizeof c->blocks);
    for(int z = 0; z < CB_WZ; z++)
        for(int x = 0; x < CB_WX; x++)
            for(int y = 0; y <= 3; y++) c->blocks[y][z][x] = CB_STONE;
    c->x = 10 * CB_ONE + CB_ONE / 2;
    c->z = 10 * CB_ONE + CB_ONE / 2;
    c->y = 4 * CB_ONE;
    c->yaw = 0;
    c->pitch = -150;                               /* regard vers le sol, devant */
    int bx, by, bz, nx, ny, nz;
    CHECK(cubes_target(&bx, &by, &bz, &nx, &ny, &nz));
    CHECK_EQ(by, 3);                               /* le sol */
    CHECK_EQ(ny, 4);                               /* la case au-dessus */
    c->selected = CB_BRICK;
    CHECK(cubes_place());
    CHECK_EQ(cubes_get(nx, ny, nz), CB_BRICK);
    CHECK_EQ(c->placed, 1);
    CHECK(cubes_break());                          /* on casse ce qu'on vient de poser */
    CHECK_EQ(cubes_get(nx, ny, nz), CB_AIR);
    CHECK_EQ(c->broken, 1);
    /* Regard vers le ciel : rien à viser */
    c->pitch = 220;
    CHECK(!cubes_target(&bx, &by, &bz, &nx, &ny, &nz));
    CHECK(!cubes_place());
    /* Le choix du bloc fait le tour */
    c->selected = CB_TYPES - 1;
    game_cubes.key(PLUS_KEY_TAB_NEXT, false);
    CHECK_EQ(c->selected, 1);
    game_cubes.key(PLUS_KEY_TAB_PREV, false);
    CHECK_EQ(c->selected, CB_TYPES - 1);
}

/* ===== Rendu ===== */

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

static void test_render_3d(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();
    shot("3d_home");

    key(PLUS_KEY_OK);                              /* Dédale 3D */
    shot("3d_dedale_title");
    key(PLUS_KEY_OK);
    plus_rand_seed(1234);                          /* labyrinthe identique à chaque fois */
    game_dedale.start();
    struct dedale_state *d = dedale_state();
    for(int i = 0; i < 40; i++) dedale_tick(1, 0, 0);
    for(int i = 0; i < 20; i++) dedale_tick(0, 1, 0);
    shot("3d_dedale");
    key(PLUS_KEY_OK);                              /* carte */
    shot("3d_dedale_map");
    (void)d;
    nav_home();

    key(PLUS_KEY_RIGHT);                           /* Cubes 3D */
    key(PLUS_KEY_OK);
    key(PLUS_KEY_OK);
    plus_rand_seed(5678);                          /* monde identique à chaque fois */
    game_cubes.start();
    struct cubes_state *c = cubes_state();
    c->fast = false;
    shot("3d_cubes");
    c->fast = true;
    shot("3d_cubes_fast");
    c->fast = false;
    c->pitch = -150;
    c->selected = CB_BRICK;
    cubes_place();
    c->selected = CB_GLASS;
    shot("3d_cubes_build");
    nav_home();
    golden_check();
}

struct test_case const threed_tests[] = {
    { "fixed_trig", test_fixed_trig },
    { "maze_generation", test_maze_generation },
    { "maze_raycast_and_walls", test_maze_raycast_and_walls },
    { "maze_crystals_and_portal", test_maze_crystals_and_portal },
    { "maze_time_limit", test_maze_time_limit },
    { "cubes_world", test_cubes_world },
    { "cubes_physics", test_cubes_physics },
    { "cubes_place_and_break", test_cubes_place_and_break },
    { "render_3d", test_render_3d },
    { NULL, NULL },
};
