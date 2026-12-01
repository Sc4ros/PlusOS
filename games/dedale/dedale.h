// Dédale : état exposé pour les tests.
#ifndef PLUSOS_DEDALE_H
#define PLUSOS_DEDALE_H

#include "../game.h"

#define DD_MAX 31            /* taille maximale du labyrinthe (impaire) */
#define DD_FX 16             /* positions en Q16 : 65536 = une case */
#define DD_ONE (1 << DD_FX)
#define DD_TICK_MS 10
#define DD_CRYSTALS_MAX 16

struct dd_sprite { int32_t x, y; bool taken; };

struct dedale_state {
    uint8_t map[DD_MAX][DD_MAX];     /* 0 vide, 1 à 3 type de mur */
    bool seen[DD_MAX][DD_MAX];       /* cases découvertes (mini-carte) */
    int size;                         /* côté du labyrinthe */
    int level;
    int32_t px, py;                   /* joueur (Q16) */
    int angle;                        /* 0 à 1023 */
    struct dd_sprite crystals[DD_CRYSTALS_MAX];
    int ncrystals;
    int32_t exit_x, exit_y;           /* portail (Q16, centre de case) */
    int32_t score;
    uint32_t level_start, now_ms, next_tick, time_limit;
    bool show_map;
    bool over;
};

struct dedale_state *dedale_state(void);
/* Crée le niveau n (labyrinthe, cristaux, portail). */
void dedale_build_level(int n);
/* Une étape de 10 ms : avance (fwd ±1), tourne (turn ±1), pas de côté (side ±1). */
void dedale_tick(int fwd, int turn, int side);
/* Distance (Q16, perpendiculaire à l'écran) jusqu'au mur dans la direction
   du regard décalée de dangle. */
int32_t dedale_cast(int dangle);
/* Nombre de cases vides accessibles depuis la position de départ. */
int dedale_reachable(void);

#endif /* PLUSOS_DEDALE_H */
