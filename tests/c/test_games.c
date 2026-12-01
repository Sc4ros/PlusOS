// Tests des petits jeux (Snake, 2048, Blocs) et de leur cadre commun.
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "lc.h"
#include "snake/snake.h"
#include "g2048/g2048.h"
#include "blocs/blocs.h"
#include "mines/mines.h"
#include "morpion/morpion.h"
#include "aligne4/aligne4.h"
#include "bricks/bricks.h"
#include "pong/pong.h"
#include "envol/envol.h"
#include "sudoku/sudoku.h"
#include "memoire/memoire.h"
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

/* Position de Snake dans l'onglet Jeux (après Dédale 3D et Cubes 3D). */
#define FIRST_2D 3   /* Dédale, Cubes, Sauts */

static void start_launcher(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_fs_remove(LC_CFG_FILE);
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();
    /* Les deux jeux 3D sont en tête de liste : on se place sur Snake. */
    for(int i = 0; i < FIRST_2D; i++) tap_ev(PLUS_KEY_RIGHT);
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
    lc_settle();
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

/* ===== Démineur ===== */

static void test_mines_first_click_safe(void)
{
    for(uint32_t seed = 1; seed <= 20; seed++) {
        plus_rand_seed(seed);
        game_mines.start();
        struct mines_state *m = mines_state();
        mines_reveal(0, 0);
        CHECK(!m->over || m->won);
        int count = 0;
        for(int y = 0; y < MINES_H; y++)
            for(int x = 0; x < MINES_W; x++) count += m->mine[y][x];
        CHECK_EQ(count, MINES_COUNT);
        CHECK(!m->mine[0][0] && !m->mine[0][1] && !m->mine[1][0] && !m->mine[1][1]);
        CHECK(m->opened >= 4);       /* le coin vide s'ouvre en zone */
    }
}

static void test_mines_flood_and_win(void)
{
    plus_rand_seed(9);
    game_mines.start();
    struct mines_state *m = mines_state();
    /* Mines à la main : toutes en haut à gauche (20 cases). */
    memset(m->mine, 0, sizeof m->mine);
    for(int i = 0; i < MINES_COUNT; i++) m->mine[i / 5][i % 5] = true;
    mines_count_all();
    m->placed = true;
    mines_reveal(MINES_W - 1, MINES_H - 1);   /* tout le reste s'ouvre */
    CHECK(m->won);
    CHECK(m->over);
    CHECK(game_mines.won());
    CHECK(game_mines.score() >= 1000);
}

static void test_mines_lose_and_flags(void)
{
    plus_rand_seed(10);
    game_mines.start();
    struct mines_state *m = mines_state();
    memset(m->mine, 0, sizeof m->mine);
    m->mine[4][8] = true;
    mines_count_all();
    m->placed = true;

    /* Un drapeau empêche d'ouvrir la case. */
    m->cx = 8; m->cy = 4;
    game_mines.key(PLUS_KEY_EXE, false);
    CHECK(m->flag[4][8]);
    CHECK_EQ(m->flags, 1);
    game_mines.key(PLUS_KEY_OK, false);
    CHECK(!m->over);
    game_mines.key(PLUS_KEY_EXE, false);
    CHECK(!m->flag[4][8]);
    game_mines.key(PLUS_KEY_OK, false);
    CHECK(m->over);
    CHECK(!m->won);
    CHECK(!game_mines.won());
}

/* ===== Morpion ===== */

static void test_morpion_rules(void)
{
    uint8_t c[9] = { 1, 1, 1, 0, 2, 2, 0, 0, 0 };
    int line[3];
    CHECK_EQ(morpion_winner(c, line), 1);
    CHECK_EQ(line[0], 0);
    uint8_t d[9] = { 2, 0, 0, 1, 2, 0, 1, 0, 2 };
    CHECK_EQ(morpion_winner(d, NULL), 2);
    uint8_t full[9] = { 1, 2, 1, 1, 2, 2, 2, 1, 1 };
    CHECK_EQ(morpion_winner(full, NULL), 3);

    /* L'ordinateur gagne s'il peut, sinon il bloque. */
    uint8_t w[9] = { 2, 2, 0, 1, 1, 0, 0, 0, 0 };
    CHECK_EQ(morpion_cpu_move(w, true), 2);
    uint8_t b[9] = { 1, 1, 0, 0, 2, 0, 0, 0, 0 };
    CHECK_EQ(morpion_cpu_move(b, true), 2);
}

/* Toutes les parties possibles contre l'ordinateur sans erreur : il ne
   perd jamais. */
static int player_wins_found;

static void explore(uint8_t c[9])
{
    for(int i = 0; i < 9; i++) {
        if(c[i]) continue;
        c[i] = 1;
        int w = morpion_winner(c, NULL);
        if(w == 1) player_wins_found++;
        if(!w) {
            int m = morpion_cpu_move(c, false);
            c[m] = 2;
            if(!morpion_winner(c, NULL)) explore(c);
            c[m] = 0;
        }
        c[i] = 0;
    }
}

static void test_morpion_cpu_never_loses(void)
{
    uint8_t c[9] = { 0 };
    player_wins_found = 0;
    explore(c);
    CHECK_EQ(player_wins_found, 0);
}

static void test_morpion_flow(void)
{
    plus_rand_seed(11);
    game_morpion.start();
    struct morpion_state *m = morpion_state();
    CHECK_EQ(m->round, 1);
    CHECK_EQ(m->phase, MP_PLAYING);
    game_morpion.key(PLUS_KEY_5, false);
    game_morpion.key(PLUS_KEY_OK, false);
    CHECK_EQ(m->cell[4], MP_PLAYER);
    CHECK_EQ(m->phase, MP_CPU_WAIT);
    CHECK(!game_morpion.step(100));       /* l'ordinateur attend un peu */
    CHECK(game_morpion.step(400));
    CHECK_EQ(m->phase, MP_PLAYING);
    int cpu = 0;
    for(int i = 0; i < 9; i++) cpu += m->cell[i] == MP_CPU;
    CHECK_EQ(cpu, 1);
    game_morpion.key(PLUS_KEY_OK, false); /* case déjà prise : rien */
    CHECK_EQ(m->phase, MP_PLAYING);
}

/* ===== Aligne 4 ===== */

static void test_aligne4_rules(void)
{
    uint8_t c[A4_ROWS][A4_COLS];
    memset(c, 0, sizeof c);
    CHECK_EQ(aligne4_drop_row(c, 0), A4_ROWS - 1);
    for(int r = 0; r < A4_ROWS; r++) c[r][0] = 1;
    CHECK_EQ(aligne4_drop_row(c, 0), -1);
    CHECK_EQ(aligne4_drop_row(c, 7), -1);
    int win[4][2];
    CHECK_EQ(aligne4_winner(c, win), 1);       /* colonne */

    memset(c, 0, sizeof c);
    for(int i = 0; i < 4; i++) c[5 - i][1 + i] = 2;
    CHECK_EQ(aligne4_winner(c, win), 2);       /* diagonale */

    memset(c, 0, sizeof c);
    c[5][0] = c[5][1] = c[5][2] = 2;
    CHECK_EQ(aligne4_winner(c, NULL), 0);
    CHECK_EQ(aligne4_cpu_move(c, 4), 3);       /* il finit sa ligne */

    memset(c, 0, sizeof c);
    c[5][1] = c[5][2] = c[5][3] = 1;   /* une seule menace : colonne 4 */
    c[5][0] = 2;
    int m = aligne4_cpu_move(c, 4);
    CHECK_EQ(m, 4);                            /* il bloque */
}

static void test_aligne4_flow(void)
{
    plus_rand_seed(12);
    game_aligne4.start();
    struct aligne4_state *a = aligne4_state();
    game_aligne4.key(PLUS_KEY_OK, false);
    CHECK_EQ(a->phase, A4_FALLING);
    game_aligne4.step(50);
    CHECK_EQ(a->phase, A4_FALLING);            /* le pion tombe encore */
    game_aligne4.step(1000);
    CHECK_EQ(a->cell[A4_ROWS - 1][3], A4_PLAYER);
    CHECK_EQ(a->phase, A4_CPU_WAIT);
    game_aligne4.step(1400);
    CHECK_EQ(a->phase, A4_FALLING);
    game_aligne4.step(3000);
    CHECK_EQ(a->phase, A4_PLAYING);
    int cpu = 0;
    for(int r = 0; r < A4_ROWS; r++)
        for(int c = 0; c < A4_COLS; c++) cpu += a->cell[r][c] == A4_CPU;
    CHECK_EQ(cpu, 1);
    game_aligne4.key(PLUS_KEY_1, false);       /* colonne directe */
    CHECK_EQ(a->fall_col, 0);
}

/* ===== Casse-briques ===== */

static void test_bricks_play(void)
{
    plus_rand_seed(13);
    game_bricks.start();
    struct bricks_state *b = bricks_state();
    int total = b->left;
    CHECK(b->stuck);
    bricks_tick(1);                            /* la balle suit la raquette */
    CHECK_EQ(b->bx / BR_FX, b->paddle_x);
    bricks_launch();
    CHECK(!b->stuck);
    CHECK(b->vy < 0);

    /* Une raquette qui suit la balle : des briques cassent, aucune vie perdue. */
    for(int i = 0; i < 20000 && b->left == total && !b->over; i++) {
        int x = b->bx / BR_FX;
        bricks_tick(x > b->paddle_x ? 1 : (x < b->paddle_x ? -1 : 0));
    }
    CHECK(b->left < total);
    CHECK(b->score > 0);
    CHECK_EQ(b->lives, 3);

    /* Raquette bloquée à gauche : la balle finit par tomber. */
    int lives = b->lives;
    for(int i = 0; i < 20000 && b->lives == lives; i++) {
        if(b->stuck) bricks_launch();
        bricks_tick(-1);
    }
    CHECK(b->lives < lives || b->level > 1);
}

static void test_bricks_level_up(void)
{
    plus_rand_seed(14);
    game_bricks.start();
    struct bricks_state *b = bricks_state();
    memset(b->hp, 0, sizeof b->hp);
    b->hp[b->rows - 1][0] = 1;
    b->left = 1;
    /* Balle juste sous la dernière brique, vers le haut. */
    b->stuck = false;
    b->bx = (PLUS_SAFE_X + 2 + 19) * BR_FX;
    b->by = (PLUS_UI_BAR_H + 2 + 16 + b->rows * 10 + 4) * BR_FX;
    b->vx = 0;
    b->vy = -40;
    for(int i = 0; i < 5 && b->level == 1; i++) bricks_tick(0);
    CHECK_EQ(b->level, 2);
    CHECK(b->stuck);
    CHECK_EQ(b->rows, 5);
    CHECK_EQ(b->hp[0][0], 2);                  /* rangée solide */
}

/* ===== Rendu des nouveaux jeux ===== */

static void open_game_at(int index)
{
    nav_home();
    tap_ev(PLUS_KEY_BACK);                     /* catégorie Jeux */
    for(int i = 0; i < 12; i++) tap_ev(PLUS_KEY_LEFT);
    for(int i = 0; i < index + FIRST_2D; i++) tap_ev(PLUS_KEY_RIGHT);
    tap_ev(PLUS_KEY_OK);
    tap_ev(PLUS_KEY_OK);
}

static void test_render_more_games(void)
{
    start_launcher();
    shot("games_home_full");

    open_game_at(3);                           /* Casse-briques */
    struct bricks_state *b = bricks_state();
    for(int c = 2; c < 6; c++) b->hp[2][c] = 0;
    b->hp[0][4] = 0;
    b->stuck = false;
    b->bx = 150 * BR_FX;
    b->by = 150 * BR_FX;
    shot("game_bricks");

    open_game_at(4);                           /* Démineur */
    struct mines_state *m = mines_state();
    plus_rand_seed(42);
    mines_reveal(3, 4);
    m->cx = 10; m->cy = 2;
    game_mines.key(PLUS_KEY_EXE, false);
    shot("game_mines");

    open_game_at(5);                           /* Aligne 4 */
    struct aligne4_state *a = aligne4_state();
    a->cell[5][3] = A4_PLAYER; a->cell[5][4] = A4_CPU; a->cell[4][3] = A4_PLAYER;
    a->cell[5][2] = A4_CPU; a->cell[4][4] = A4_PLAYER;
    a->cursor = 5;
    shot("game_aligne4");

    open_game_at(6);                           /* Morpion */
    struct morpion_state *mp = morpion_state();
    mp->cell[4] = MP_PLAYER; mp->cell[0] = MP_CPU; mp->cell[8] = MP_PLAYER;
    mp->cursor = 2;
    shot("game_morpion");

    golden_check();
}

/* ===== Raquettes (pong) ===== */

static void test_pong_serve_and_points(void)
{
    plus_rand_seed(21);
    game_pong.start();
    struct pong_state *p = pong_state();
    CHECK_EQ(p->vx, 0);
    for(int i = 0; i < 60; i++) pong_tick(0);
    CHECK(p->vx > 0);                          /* service vers l'ordinateur */

    /* Balle qui passe l'ordinateur, trop loin de sa raquette : point. */
    p->cpu_y = PLUS_UI_BAR_H + 30;
    p->by = 200 * PONG_FX;
    p->vy = 0;
    p->bx = 380 * PONG_FX;
    p->vx = 40;
    for(int i = 0; i < 20 && p->player == 0; i++) pong_tick(0);
    CHECK_EQ(p->player, 1);
    CHECK(p->serve_wait > 0);

    /* La raquette du joueur renvoie la balle. */
    for(int i = 0; i < 70; i++) pong_tick(0);
    p->bx = 40 * PONG_FX;
    p->by = p->player_y * PONG_FX;
    p->vx = -30;
    p->vy = 0;
    for(int i = 0; i < 20 && p->vx < 0; i++) pong_tick(0);
    CHECK(p->vx > 0);
    CHECK_EQ(p->rally, 1);
    CHECK_EQ(p->cpu, 0);

    /* 7 points : partie gagnée. */
    p->player = PONG_WIN - 1;
    p->cpu_y = PLUS_UI_BAR_H + 30;
    p->bx = 380 * PONG_FX;
    p->by = 200 * PONG_FX;
    p->vx = 40;
    p->vy = 0;
    for(int i = 0; i < 20 && !p->over; i++) pong_tick(0);
    CHECK(p->over);
    CHECK(game_pong.won());
    CHECK(game_pong.score() > PONG_WIN * 10);
}

static void test_pong_paddle_limits(void)
{
    plus_rand_seed(22);
    game_pong.start();
    struct pong_state *p = pong_state();
    for(int i = 0; i < 500; i++) pong_tick(-1);
    int top = p->player_y;
    for(int i = 0; i < 50; i++) pong_tick(-1);
    CHECK_EQ(p->player_y, top);                /* bloquée en haut */
    CHECK(top > PLUS_UI_BAR_H);
}

/* ===== Envol ===== */

static void test_envol_flight(void)
{
    plus_rand_seed(23);
    game_envol.start();
    struct envol_state *e = envol_state();
    int32_t y0 = e->y;
    for(int i = 0; i < 100; i++) envol_tick();
    CHECK(!e->started);                        /* il attend le premier coup d'aile */
    CHECK(e->y - y0 <= 2 * ENVOL_FX && y0 - e->y <= 2 * ENVOL_FX);

    envol_flap();
    CHECK(e->vy < 0);
    int32_t before = e->y;
    for(int i = 0; i < 10; i++) envol_tick();
    CHECK(e->y < before);                      /* il monte... */
    for(int i = 0; i < 60; i++) envol_tick();
    CHECK(e->vy > 0);                          /* ...puis retombe */

    /* Sans coup d'aile, il finit par toucher le sol. */
    for(int i = 0; i < 500 && !e->over; i++) envol_tick();
    CHECK(e->over);
}

static void test_envol_columns(void)
{
    plus_rand_seed(24);
    game_envol.start();
    struct envol_state *e = envol_state();
    envol_flap();
    /* Une colonne juste devant, passage à la hauteur de l'avion. */
    for(int i = 0; i < ENVOL_COLS; i++) e->cols[i].x = 2000 * ENVOL_FX;
    e->cols[0].x = (envol_plane_x() + 10) * ENVOL_FX;
    e->cols[0].gap_y = e->y / ENVOL_FX;
    e->cols[0].gap_h = 120;
    for(int i = 0; i < 40 && e->score == 0 && !e->over; i++) {
        if(e->vy > 10) envol_flap();
        envol_tick();
    }
    CHECK_EQ(e->score, 1);
    CHECK(!e->over);

    /* Passage loin de l'avion : collision. */
    e->cols[1].x = (envol_plane_x() + 10) * ENVOL_FX;
    e->cols[1].gap_y = e->y / ENVOL_FX + 60;
    e->cols[1].gap_h = 40;
    for(int i = 0; i < 40 && !e->over; i++) {
        if(e->vy > 10) envol_flap();
        envol_tick();
    }
    CHECK(e->over);
}

/* ===== Sudoku ===== */

static void test_sudoku_generator(void)
{
    for(uint32_t seed = 1; seed <= 3; seed++) {
        plus_rand_seed(seed * 101);
        game_sudoku.start();
        struct sudoku_state *s = sudoku_state();
        int givens = 0;
        for(int i = 0; i < 81; i++) {
            if(s->grid[i]) {
                givens++;
                CHECK(s->given[i]);
                CHECK_EQ(s->grid[i], s->solution[i]);
            }
            CHECK(s->solution[i] >= 1 && s->solution[i] <= 9);
            CHECK(!sudoku_conflict(s->solution, i));
        }
        CHECK(givens >= SUDOKU_GIVENS && givens <= 40);
        CHECK_EQ(sudoku_count_solutions(s->grid, 2), 1);   /* solution unique */
    }
    uint8_t empty[81] = { 0 };
    CHECK_EQ(sudoku_count_solutions(empty, 2), 2);
}

static void test_sudoku_play(void)
{
    plus_rand_seed(25);
    game_sudoku.start();
    struct sudoku_state *s = sudoku_state();
    int free_cell = 0, given_cell = 0;
    while(s->given[free_cell]) free_cell++;
    while(!s->given[given_cell]) given_cell++;

    s->cursor = free_cell;
    game_sudoku.key(PLUS_KEY_5, false);
    CHECK_EQ(s->grid[free_cell], 5);
    game_sudoku.key(PLUS_KEY_DEL, false);
    CHECK_EQ(s->grid[free_cell], 0);
    s->cursor = given_cell;
    uint8_t g = s->grid[given_cell];
    game_sudoku.key(PLUS_KEY_1, false);
    CHECK_EQ(s->grid[given_cell], g);          /* chiffre donné : intouchable */

    /* Un doublon est signalé. */
    uint8_t row[81];
    memcpy(row, s->solution, 81);
    row[1] = row[0];
    CHECK(sudoku_conflict(row, 1));
    CHECK(sudoku_conflict(row, 0));

    /* Navigation qui fait le tour */
    s->cursor = 0;
    game_sudoku.key(PLUS_KEY_LEFT, false);
    CHECK_EQ(s->cursor, 8);
    game_sudoku.key(PLUS_KEY_UP, false);
    CHECK_EQ(s->cursor, 80);

    /* Remplir avec la solution : gagné. */
    for(int i = 0; i < 81; i++) {
        if(s->given[i]) continue;
        s->cursor = i;
        game_sudoku.key((plus_key_t)(PLUS_KEY_1 + s->solution[i] - 1), false);
    }
    CHECK(s->won);
    CHECK(game_sudoku.over());
    CHECK(game_sudoku.score() >= 1000);
}

/* ===== Mémoire ===== */

static void test_memoire_rounds(void)
{
    plus_rand_seed(26);
    game_memoire.start();
    struct memoire_state *m = memoire_state();
    CHECK_EQ(m->len, 1);
    CHECK_EQ(m->phase, MEM_SHOW);
    memoire_press(m->seq[0]);                  /* trop tôt : ignoré */
    CHECK(!m->over);
    game_memoire.step(500);
    CHECK_EQ(m->lit, m->seq[0]);               /* la couleur s'allume */
    game_memoire.step(2000);
    CHECK_EQ(m->phase, MEM_INPUT);

    memoire_press(m->seq[0]);
    CHECK_EQ(m->phase, MEM_GOOD);
    CHECK_EQ(game_memoire.score(), 1);
    game_memoire.step(2800);
    CHECK_EQ(m->len, 2);
    CHECK_EQ(m->phase, MEM_SHOW);
    game_memoire.step(6000);
    CHECK_EQ(m->phase, MEM_INPUT);

    memoire_press(m->seq[0]);
    memoire_press((m->seq[1] + 1) % 4);        /* erreur */
    CHECK(m->over);
    CHECK_EQ(game_memoire.score(), 1);
}

static void test_render_new_games(void)
{
    start_launcher();
    open_game_at(7);                           /* Raquettes */
    struct pong_state *p = pong_state();
    p->player = 3; p->cpu = 2;
    p->serve_wait = 0;
    p->bx = 250 * PONG_FX; p->by = 90 * PONG_FX;
    p->cpu_y = 100; p->player_y = 140;
    shot("game_pong");

    open_game_at(8);                           /* Envol */
    struct envol_state *e = envol_state();
    e->started = true;
    e->score = 7;
    e->cols[0].x = 150 * ENVOL_FX; e->cols[0].gap_y = 110; e->cols[0].gap_h = 64;
    e->cols[1].x = 290 * ENVOL_FX; e->cols[1].gap_y = 80; e->cols[1].gap_h = 64;
    e->y = 100 * ENVOL_FX; e->vy = -20;
    shot("game_envol");

    open_game_at(9);                           /* Sudoku */
    struct sudoku_state *s = sudoku_state();
    int filled = 0;
    for(int i = 0; i < 81 && filled < 12; i++)
        if(!s->given[i]) { s->grid[i] = s->solution[i]; filled++; }
    for(int i = 80; i >= 0; i--)
        if(!s->grid[i]) { s->grid[i] = s->solution[i] % 9 + 1; s->cursor = i; break; }
    shot("game_sudoku");

    open_game_at(10);                          /* Mémoire */
    game_memoire.step(500);
    shot("game_memoire");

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
    { "mines_first_click_safe", test_mines_first_click_safe },
    { "mines_flood_and_win", test_mines_flood_and_win },
    { "mines_lose_and_flags", test_mines_lose_and_flags },
    { "morpion_rules", test_morpion_rules },
    { "morpion_cpu_never_loses", test_morpion_cpu_never_loses },
    { "morpion_flow", test_morpion_flow },
    { "aligne4_rules", test_aligne4_rules },
    { "aligne4_flow", test_aligne4_flow },
    { "bricks_play", test_bricks_play },
    { "bricks_level_up", test_bricks_level_up },
    { "render_more_games", test_render_more_games },
    { "pong_serve_and_points", test_pong_serve_and_points },
    { "pong_paddle_limits", test_pong_paddle_limits },
    { "envol_flight", test_envol_flight },
    { "envol_columns", test_envol_columns },
    { "sudoku_generator", test_sudoku_generator },
    { "sudoku_play", test_sudoku_play },
    { "memoire_rounds", test_memoire_rounds },
    { "render_new_games", test_render_new_games },
    { NULL, NULL },
};
