// Orbite : état exposé pour les tests.
#ifndef PLUSOS_ORBITE_H
#define PLUSOS_ORBITE_H

#include "../game.h"

#define OR_ROWS 4
#define OR_COLS 8
#define OR_SHOTS 6
#define OR_BOMBS 8
#define OR_TICK_MS 10

struct or_shot { int16_t x, y; bool on; };

struct orbite_state {
    bool alive[OR_ROWS][OR_COLS];
    int left;                        /* ennemis restants */
    int fx, fy;                      /* coin de la formation */
    int fdir;                        /* +1 droite, -1 gauche */
    int fspeed;                      /* étapes entre deux pas de la formation */
    int fcount;
    int ship_x;
    struct or_shot shots[OR_SHOTS], bombs[OR_BOMBS];
    int cooldown;
    int lives, wave, invincible;
    int32_t score;
    uint32_t ticks, next_tick;
    bool over;
};

struct orbite_state *orbite_state(void);
/* Une étape de 10 ms : dir -1, 0, +1 ; fire : tirer si possible. */
void orbite_tick(int dir, bool fire);
void orbite_new_wave(void);

#endif /* PLUSOS_ORBITE_H */
