// Raquettes (dossier pong) : état exposé pour les tests.
#ifndef PLUSOS_PONG_H
#define PLUSOS_PONG_H

#include "../game.h"

#define PONG_FX 16          /* positions en 1/16 de pixel */
#define PONG_TICK_MS 10
#define PONG_WIN 7          /* points pour gagner */

struct pong_state {
    int32_t bx, by, vx, vy;  /* balle */
    int player_y, cpu_y;     /* centre des raquettes (pixels) */
    int player, cpu;         /* points */
    int serve_wait;          /* étapes avant le service */
    int serve_dir;           /* +1 : vers l'ordinateur */
    int rally;               /* échanges du point en cours */
    uint32_t next_tick;
    bool over;
};

struct pong_state *pong_state(void);
/* Une étape de 10 ms. dir : -1 haut, 0, +1 bas (raquette du joueur). */
void pong_tick(int dir);

#endif /* PLUSOS_PONG_H */
