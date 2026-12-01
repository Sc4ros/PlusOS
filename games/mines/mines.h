// Démineur : état exposé pour les tests.
#ifndef PLUSOS_MINES_H
#define PLUSOS_MINES_H

#include "../game.h"

#define MINES_W 16
#define MINES_H 9
#define MINES_COUNT 20

struct mines_state {
    bool mine[MINES_H][MINES_W];
    bool open[MINES_H][MINES_W];
    bool flag[MINES_H][MINES_W];
    uint8_t near[MINES_H][MINES_W];   /* mines voisines */
    int cx, cy;                       /* curseur */
    bool placed;                      /* mines posées au premier coup */
    int opened, flags;
    uint32_t start_ms, now_ms;
    bool over, won;
};

struct mines_state *mines_state(void);
/* Pose les mines en évitant les 9 cases autour de (x, y). */
void mines_place(int x, int y);
/* Ouvre une case (et la zone vide autour). */
void mines_reveal(int x, int y);
/* Recalcule les nombres après une modification manuelle (tests). */
void mines_count_all(void);

#endif /* PLUSOS_MINES_H */
