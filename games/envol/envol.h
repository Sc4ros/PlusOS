// Envol : état exposé pour les tests.
#ifndef PLUSOS_ENVOL_H
#define PLUSOS_ENVOL_H

#include "../game.h"

#define ENVOL_FX 16
#define ENVOL_TICK_MS 10
#define ENVOL_COLS 4

struct envol_col {
    int32_t x;        /* bord gauche (1/16 px) */
    int gap_y;        /* centre du passage (pixels) */
    int gap_h;        /* hauteur du passage (pixels) */
    bool passed;
};

struct envol_state {
    int32_t y, vy;    /* avion (1/16 px) ; x est fixe */
    struct envol_col cols[ENVOL_COLS];
    bool started;     /* la partie commence au premier coup d'aile */
    int32_t score;
    uint32_t ticks, next_tick;
    bool over;
};

struct envol_state *envol_state(void);
void envol_flap(void);
void envol_tick(void);
/* Position fixe de l'avion et taille du terrain (tests). */
int envol_plane_x(void);
int envol_ground_y(void);

#endif /* PLUSOS_ENVOL_H */
