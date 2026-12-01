// Snake : état exposé pour les tests.
#ifndef PLUSOS_SNAKE_H
#define PLUSOS_SNAKE_H

#include "../game.h"

#define SNAKE_W 32
#define SNAKE_H 16
#define SNAKE_MAX (SNAKE_W * SNAKE_H)

enum { SNAKE_UP, SNAKE_DOWN, SNAKE_LEFT, SNAKE_RIGHT };

struct snake_cell { int8_t x, y; };

struct snake_state {
    struct snake_cell body[SNAKE_MAX];   /* body[0] = tête */
    int len;
    int dir;
    int8_t queue[2];                     /* virages demandés d'avance */
    int queued;
    int food_x, food_y;                  /* -1 : plus de place */
    int32_t score;
    uint32_t interval, next_step;        /* ms */
    bool over;
};

struct snake_state const *snake_state(void);
/* Fait avancer le serpent d'une case (tests). */
void snake_advance(void);
/* Place la nourriture (tests). */
void snake_set_food(int x, int y);

#endif /* PLUSOS_SNAKE_H */
