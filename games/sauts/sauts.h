// Sauts : état exposé pour les tests.
#ifndef PLUSOS_SAUTS_H
#define PLUSOS_SAUTS_H

#include "../game.h"

#define SA_ROWS 16
#define SA_MAX_W 128
#define SA_TILE 12
#define SA_FX 256                 /* positions en 1/256 de pixel */
#define SA_TICK_MS 10
#define SA_LEVELS 3
#define SA_MAX_EN 12
#define SA_PW 8                   /* boîte du joueur, en pixels */
#define SA_PH 11

struct sa_enemy {
    int x, y;                     /* coin haut gauche, en 1/256 px */
    int dir;
    bool alive;
    int squash;                   /* temps restant de l'animation d'écrasement */
};

struct sauts_state {
    int level;                    /* 0 à SA_LEVELS - 1 */
    int w;                        /* largeur du niveau en cases */
    char map[SA_ROWS][SA_MAX_W];
    int px, py, vx, vy;           /* joueur : coin haut gauche et vitesse */
    bool on_ground;
    int coyote, jump_buf, facing, walk;
    int spawn_x, spawn_y;
    struct sa_enemy en[SA_MAX_EN];
    int n_en;
    int lives, coins;
    int32_t score;
    int invincible, dead_timer, win_timer;
    int cam;                      /* défilement, en pixels */
    uint32_t ticks, level_ticks, next_tick;
    bool over, won;
};

struct sauts_state *sauts_state(void);
void sauts_load_level(int level);
/* Une étape de 10 ms. dir : -1, 0, +1 ; jump_held : touche de saut tenue. */
void sauts_tick(int dir, bool jump_held);
/* Appui sur la touche de saut (gardé quelques étapes en mémoire). */
void sauts_press_jump(void);
/* Case du niveau, '#' hors des bords gauche et droit. */
char sauts_tile(int tx, int ty);

#endif /* PLUSOS_SAUTS_H */
