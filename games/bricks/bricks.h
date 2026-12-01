// Casse-briques : état exposé pour les tests.
#ifndef PLUSOS_BRICKS_H
#define PLUSOS_BRICKS_H

#include "../game.h"

#define BR_COLS 10
#define BR_ROWS_MAX 7
#define BR_TICK_MS 10
/* Les positions sont en 1/16 de pixel. */
#define BR_FX 16

struct bricks_state {
    uint8_t hp[BR_ROWS_MAX][BR_COLS];   /* 0 = cassée */
    int rows;
    int left;                           /* briques restantes */
    int paddle_x;                       /* centre de la raquette (pixels) */
    int32_t bx, by, vx, vy;             /* balle (1/16 px) */
    bool stuck;                         /* balle posée sur la raquette */
    int lives, level;
    int32_t score;
    uint32_t next_tick;
    bool over;
};

struct bricks_state *bricks_state(void);
/* Une étape de 10 ms. dir : -1 gauche, 0, +1 droite. */
void bricks_tick(int dir);
/* Lance la balle posée sur la raquette. */
void bricks_launch(void);
/* Construit les briques du niveau courant. */
void bricks_build_level(void);

#endif /* PLUSOS_BRICKS_H */
