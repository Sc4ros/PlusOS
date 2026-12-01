// Tests des petits jeux (Snake, 2048, Blocs) et de leur cadre commun.
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "lc.h"
#include "snake/snake.h"
#include "g2048/g2048.h"
#include "blocs/blocs.h"
#include "test.h"

/* ===== Snake ===== */

static void snake_turn(plus_key_t k)
{
    game_snake.key(k, false);
    snake_advance();
}

static void test_snake_moves(void)
{
    plus_rand_seed(1);
    game_snake.start();
    struct snake_state const *s = snake_state();
    CHECK_EQ(s->len, 4);
    CHECK_EQ(s->body[0].x, SNAKE_W / 2);
    CHECK_EQ(s->body[0].y, SNAKE_H / 2);

    /* Pas de déplacement avant le premier intervalle. */
    CHECK(!game_snake.step(149));
    CHECK(game_snake.step(150));
    CHECK_EQ(s->body[0].x, SNAKE_W / 2 + 1);

    /* Demi-tour direct refusé. */
    snake_turn(PLUS_KEY_LEFT);
    CHECK_EQ(s->body[0].x, SNAKE_W / 2 + 2);
    snake_turn(PLUS_KEY_UP);
    CHECK_EQ(s->body[0].y, SNAKE_H / 2 - 1);

    /* Deux virages d'avance : demi-tour en deux appuis. */
    game_snake.key(PLUS_KEY_LEFT, false);
    game_snake.key(PLUS_KEY_DOWN, false);
    snake_advance();
    snake_advance();
    CHECK_EQ(s->body[0].y, SNAKE_H / 2);
    CHECK(!s->over);
}

static void test_snake_eat_and_walls(void)
{
    plus_rand_seed(2);
    game_snake.start();
    struct snake_state const *s = snake_state();
    snake_set_food(SNAKE_W / 2 + 1, SNAKE_H / 2);
    snake_advance();
    CHECK_EQ(s->len, 5);
    CHECK_EQ(s->score, 10);
    CHECK(s->interval < 150);
    /* La nouvelle baie n'est jamais sur le serpent. */
    for(int i = 0; i < s->len; i++)
        CHECK(s->body[i].x != s->food_x || s->body[i].y != s->food_y);

    /* Tout droit jusqu'au mur. */
    snake_set_food(0, 0);
    int steps = 0;
    while(!s->over && steps < 100) { snake_advance(); steps++; }
    CHECK(s->over);
    CHECK_EQ(steps, SNAKE_W - (SNAKE_W / 2 + 1));
    CHECK(game_snake.over());
}

static void test_snake_bites_itself(void)
{
    plus_rand_seed(3);
    game_snake.start();
    struct snake_state const *s = snake_state();
    snake_set_food(SNAKE_W / 2 + 1, SNAKE_H / 2);
    snake_advance();                 /* 5 cases */
    snake_set_food(0, 0);
    snake_turn(PLUS_KEY_UP);
    snake_turn(PLUS_KEY_LEFT);
    CHECK(!s->over);
    snake_turn(PLUS_KEY_DOWN);       /* retombe sur son corps */
    CHECK(s->over);
}

static void test_snake_follow_tail(void)
{
    /* Avancer dans la case que la queue quitte est permis. */
    plus_rand_seed(4);
    game_snake.start();
    struct snake_state const *s = snake_state();
    snake_set_food(0, 0);
    snake_turn(PLUS_KEY_UP);
    snake_turn(PLUS_KEY_LEFT);
    snake_turn(PLUS_KEY_DOWN);       /* 4 cases : la queue part à temps */
    CHECK(!s->over);
}

/* ===== 2048 ===== */

static void set_row(int y, int a, int b, int c, int d)
{
    uint8_t (*g)[G2048_N] = g2048_grid();
    g[y][0] = (uint8_t)a; g[y][1] = (uint8_t)b; g[y][2] = (uint8_t)c; g[y][3] = (uint8_t)d;
}

static bool row_is(int y, int a, int b, int c, int d)
{
    uint8_t (*g)[G2048_N] = g2048_grid();
    return g[y][0] == a && g[y][1] == b && g[y][2] == c && g[y][3] == d;
}

static void clear_2048(void)
{
    plus_rand_seed(5);
    game_2048.start();
    memset(g2048_grid(), 0, G2048_N * G2048_N);
    g2048_set_score(0);
}

static void test_2048_slide(void)
{
    clear_2048();
    set_row(0, 1, 1, 1, 1);           /* 2 2 2 2 */
    set_row(1, 1, 0, 1, 2);           /* 2 . 2 4 */
    set_row(2, 1, 1, 2, 0);           /* 2 2 4 . */
    set_row(3, 3, 2, 1, 0);           /* 8 4 2 . : rien ne bouge à gauche */
    CHECK(g2048_slide(G2048_LEFT));
    CHECK(row_is(0, 2, 2, 0, 0));     /* une seule fusion par tuile */
    CHECK(row_is(1, 2, 2, 0, 0));     /* 4 et 4 ne refusionnent pas */
    CHECK(row_is(2, 2, 2, 0, 0));
    CHECK(row_is(3, 3, 2, 1, 0));
    CHECK_EQ(game_2048.score(), 4 + 4 + 4 + 4);

    clear_2048();
    set_row(0, 1, 1, 2, 0);
    CHECK(g2048_slide(G2048_RIGHT));
    CHECK(row_is(0, 0, 0, 2, 2));

    clear_2048();
    set_row(0, 1, 0, 0, 0);
    set_row(3, 1, 0, 0, 0);
    CHECK(g2048_slide(G2048_UP));
    CHECK(row_is(0, 2, 0, 0, 0));
    CHECK(row_is(3, 0, 0, 0, 0));
    CHECK(g2048_slide(G2048_DOWN));
    CHECK(row_is(3, 2, 0, 0, 0));
    CHECK(!g2048_slide(G2048_DOWN));  /* déjà en bas : rien ne bouge */
}

static void test_2048_game_flow(void)
{
    plus_rand_seed(6);
    game_2048.start();
    int tiles = 0;
    uint8_t (*g)[G2048_N] = g2048_grid();
    for(int i = 0; i < 16; i++) if(g[i / 4][i % 4]) tiles++;
    CHECK_EQ(tiles, 2);

    /* Un coup qui bouge ajoute une tuile. */
    clear_2048();
    set_row(0, 0, 0, 0, 1);
    game_2048.key(PLUS_KEY_LEFT, false);
    tiles = 0;
    for(int i = 0; i < 16; i++) if(g[i / 4][i % 4]) tiles++;
    CHECK_EQ(tiles, 2);
    /* Un coup sans effet n'en ajoute pas. */
    clear_2048();
    set_row(0, 1, 0, 0, 0);
    game_2048.key(PLUS_KEY_LEFT, false);
    tiles = 0;
    for(int i = 0; i < 16; i++) if(g[i / 4][i % 4]) tiles++;
    CHECK_EQ(tiles, 1);

    /* Grille pleine sans paire : fin de partie. */
    clear_2048();
    for(int y = 0; y < 4; y++)
        for(int x = 0; x < 4; x++) g[y][x] = (uint8_t)(1 + ((x + y) & 1));
    CHECK(!g2048_can_move());
    g[0][0] = g[0][1];
    CHECK(g2048_can_move());
}

/* ===== Blocs ===== */

static void blocs_fresh(void)
{
    plus_rand_seed(7);
    game_blocs.start();
}

static void test_blocs_rotation(void)
{
    blocs_fresh();
    struct blocs_state *s = blocs_state();
    for(int type = 0; type < BLOCS_TYPES; type++) {
        struct blocs_piece p = { type, 0, 3, 5 };
        int a[4][2], b[4][2];
        blocs_cells(&p, a);
        p.rot = 4;                       /* un tour complet */
        blocs_cells(&p, b);
        CHECK(!memcmp(a, b, sizeof a));
    }
    /* Le carré ne change pas en tournant. */
    struct blocs_piece o = { 1, 0, 0, 0 }, o1 = { 1, 1, 0, 0 };
    int a[4][2], b[4][2], hit = 0;
    blocs_cells(&o, a);
    blocs_cells(&o1, b);
    for(int i = 0; i < 4; i++)
        for(int j = 0; j < 4; j++)
            if(a[i][0] == b[j][0] && a[i][1] == b[j][1]) hit++;
    CHECK_EQ(hit, 4);

    /* Contre le mur gauche, la rotation décale la pièce au lieu d'échouer. */
    s->cur.type = 0;
    s->cur.rot = 1;
    s->cur.y = 5;
    while(blocs_move(-1)) {}
    CHECK(blocs_rotate(+1));
    CHECK(blocs_fits(&s->cur));
}

static void test_blocs_lines(void)
{
    blocs_fresh();
    struct blocs_state *s = blocs_state();
    for(int x = 0; x < BLOCS_W; x++) {
        s->board[BLOCS_H - 1][x] = 1;
        s->board[BLOCS_H - 2][x] = 2;
    }
    s->board[BLOCS_H - 3][4] = 3;
    CHECK_EQ(blocs_clear_lines(), 2);
    CHECK_EQ(s->score, 300);
    CHECK_EQ(s->lines, 2);
    CHECK_EQ(s->board[BLOCS_H - 1][4], 3);   /* le reste descend */
    CHECK_EQ(s->board[BLOCS_H - 1][0], 0);

    /* Niveau suivant toutes les 10 lignes : plus de points, chute plus rapide. */
    s->lines = 9;
    for(int x = 0; x < BLOCS_W; x++) s->board[BLOCS_H - 1][x] = 1;
    CHECK_EQ(blocs_clear_lines(), 1);
    CHECK_EQ(s->level, 2);
    CHECK(blocs_fall_interval() < 800);
    s->level = 30;
    CHECK_EQ(blocs_fall_interval(), 60);
}

static void test_blocs_drop_and_over(void)
{
    blocs_fresh();
    struct blocs_state *s = blocs_state();
    int before = s->next;
    blocs_hard_drop();
    int filled = 0;
    for(int x = 0; x < BLOCS_W; x++) if(s->board[BLOCS_H - 1][x]) filled++;
    CHECK(filled >= 1);                       /* posée tout en bas */
    CHECK_EQ(s->cur.type, before);            /* la suivante arrive */
    CHECK(s->score > 0);

    /* Sac de 7 : chaque forme une fois. */
    bool seen[BLOCS_TYPES] = { false };
    for(int i = 0; i < BLOCS_TYPES; i++) seen[s->bag[i]] = true;
    for(int i = 0; i < BLOCS_TYPES; i++) CHECK(seen[i]);

    /* Pile jusqu'en haut : fin de partie. */
    blocs_fresh();
    for(int y = BLOCS_HIDDEN; y < BLOCS_H; y++)
        for(int x = 1; x < BLOCS_W; x++) s->board[y][x] = 1;
    blocs_hard_drop();
    CHECK(s->over);
    CHECK(game_blocs.over());
}

static void test_blocs_gravity(void)
{
    blocs_fresh();
    struct blocs_state *s = blocs_state();
    int y0 = s->cur.y;
    CHECK(!game_blocs.step(799));
    CHECK(game_blocs.step(800));
    CHECK_EQ(s->cur.y, y0 + 1);
    game_blocs.key(PLUS_KEY_DOWN, false);
    CHECK_EQ(s->cur.y, y0 + 2);
    CHECK_EQ(s->score, 1);
}

/* ===== Cadre commun (titre, pause, record) ===== */

static void tap_ev(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static void start_launcher(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_fs_remove(LC_CFG_FILE);
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();
}

static void test_shell_record(void)
{
    start_launcher();
    tap_ev(PLUS_KEY_OK);                    /* Snake : écran titre */
    CHECK(nav_top() == &screen_game);
    tap_ev(PLUS_KEY_OK);                    /* jouer */
    snake_set_food(SNAKE_W / 2 + 1, SNAKE_H / 2);
    plus_headless_advance(10000);           /* droit dans le mur */
    launcher_frame();
    CHECK(snake_state()->over);
    CHECK_EQ(snake_state()->score, 10);

    /* Le record est écrit dans PLUSOS.SAV. */
    plus_save_load();
    uint8_t b[4];
    CHECK_EQ(plus_save_get("SNAKE", b, sizeof b, NULL), 4);
    CHECK_EQ(b[0], 10);

    /* OK rejoue, BACK revient au titre, BACK quitte. */
    tap_ev(PLUS_KEY_OK);
    CHECK(!snake_state()->over);
    tap_ev(PLUS_KEY_HOME);
    CHECK(nav_top() == &screen_home);
}

static void test_shell_pause_stops_clock(void)
{
    start_launcher();
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_OK);
    int x0 = snake_state()->body[0].x;
    tap_ev(PLUS_KEY_BACK);                  /* pause */
    plus_headless_advance(60000);
    launcher_frame();
    CHECK_EQ(snake_state()->body[0].x, x0); /* rien ne bouge en pause */
    tap_ev(PLUS_KEY_OK);                    /* Reprendre */
    plus_headless_advance(100);
    launcher_frame();
    CHECK(!snake_state()->over);
    CHECK_EQ(snake_state()->body[0].x, x0);
    plus_headless_advance(60);
    launcher_frame();
    CHECK_EQ(snake_state()->body[0].x, x0 + 1);

    /* Pause > Quitter : retour à l'écran titre. */
    tap_ev(PLUS_KEY_BACK);
    tap_ev(PLUS_KEY_DOWN);
    tap_ev(PLUS_KEY_DOWN);
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
}

static void test_shell_keys_reach_game(void)
{
    start_launcher();
    tap_ev(PLUS_KEY_RIGHT);                 /* 2048 */
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_OK);
    clear_2048();
    set_row(0, 0, 0, 0, 1);
    tap_ev(PLUS_KEY_LEFT);
    CHECK_EQ(g2048_grid()[0][0], 1);
}

/* ===== Rendu ===== */

static void shot(char const *name)
{
    nav_dirty();
    launcher_frame();
    golden_take(name);
}

static void test_render_games(void)
{
    start_launcher();
    shot("game_home");

    tap_ev(PLUS_KEY_OK);
    shot("game_snake_title");
    tap_ev(PLUS_KEY_OK);
    for(int i = 0; i < 6; i++) {
        snake_set_food(SNAKE_W / 2 + 1 + i, SNAKE_H / 2);
        snake_advance();
    }
    game_snake.key(PLUS_KEY_UP, false);
    snake_advance();
    snake_set_food(20, 3);
    shot("game_snake_play");
    tap_ev(PLUS_KEY_BACK);
    shot("game_snake_pause");
    nav_home();

    tap_ev(PLUS_KEY_RIGHT);
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_OK);
    clear_2048();
    uint8_t (*g)[G2048_N] = g2048_grid();
    for(int i = 0; i < 16; i++) g[i / 4][i % 4] = (uint8_t)(i < 13 ? i : 0);
    g2048_set_score(12345);
    shot("game_2048");
    nav_home();

    tap_ev(PLUS_KEY_RIGHT);
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_OK);
    struct blocs_state *s = blocs_state();
    for(int y = BLOCS_H - 4; y < BLOCS_H; y++)
        for(int x = 0; x < BLOCS_W; x++)
            if((x + y) % 4) s->board[y][x] = (uint8_t)(1 + (x + y) % 7);
    shot("game_blocs");

    /* Fin de partie avec un record : pile jusqu'en haut, colonne 0 vide
       pour qu'aucune ligne ne s'efface. */
    for(int y = BLOCS_HIDDEN; y < BLOCS_H; y++)
        for(int x = 0; x < BLOCS_W; x++) s->board[y][x] = x ? (uint8_t)(1 + y % 7) : 0;
    s->score = 4200;
    tap_ev(PLUS_KEY_EXE);
    CHECK(s->over);
    shot("game_blocs_over");

    golden_check();
}

struct test_case const games_tests[] = {
    { "snake_moves", test_snake_moves },
    { "snake_eat_and_walls", test_snake_eat_and_walls },
    { "snake_bites_itself", test_snake_bites_itself },
    { "snake_follow_tail", test_snake_follow_tail },
    { "2048_slide", test_2048_slide },
    { "2048_game_flow", test_2048_game_flow },
    { "blocs_rotation", test_blocs_rotation },
    { "blocs_lines", test_blocs_lines },
    { "blocs_drop_and_over", test_blocs_drop_and_over },
    { "blocs_gravity", test_blocs_gravity },
    { "shell_record", test_shell_record },
    { "shell_pause_stops_clock", test_shell_pause_stops_clock },
    { "shell_keys_reach_game", test_shell_keys_reach_game },
    { "render_games", test_render_games },
    { NULL, NULL },
};
