// Cubes : état exposé pour les tests.
#ifndef PLUSOS_CUBES_H
#define PLUSOS_CUBES_H

#include "../game.h"

#define CB_WX 32
#define CB_WY 16
#define CB_WZ 32
#define CB_FX 16                   /* positions en Q16 : 65536 = un bloc */
#define CB_ONE (1 << CB_FX)
#define CB_TICK_MS 10

enum {
    CB_AIR, CB_GRASS, CB_DIRT, CB_STONE, CB_WOOD, CB_LEAVES, CB_SAND,
    CB_PLANKS, CB_BRICK, CB_GLASS, CB_TYPES
};

struct cubes_state {
    uint8_t blocks[CB_WY][CB_WZ][CB_WX];
    int32_t x, y, z;               /* pieds du joueur (Q16) */
    int32_t vy;                    /* vitesse verticale (Q16 par étape) */
    int yaw, pitch;                /* angles (sur 1024) */
    bool on_ground;
    int selected;                  /* bloc choisi (CB_PLANKS par défaut) */
    bool fast;                     /* rendu basse résolution */
    int32_t placed, broken;
    uint32_t next_tick;
};

struct cubes_state *cubes_state(void);
/* Génère le monde (relief, arbres) à partir du hasard courant. */
void cubes_generate(void);
uint8_t cubes_get(int x, int y, int z);
/* Une étape de 10 ms : avancer, tourner, regarder, pas de côté, sauter. */
void cubes_tick(int fwd, int turn, int look, int side, bool jump);
/* Bloc visé au centre de l'écran : retourne false s'il n'y en a pas. Remplit
   la position du bloc et celle de la case vide devant la face touchée. */
bool cubes_target(int *bx, int *by, int *bz, int *nx, int *ny, int *nz);
bool cubes_place(void);
bool cubes_break(void);

#endif /* PLUSOS_CUBES_H */
