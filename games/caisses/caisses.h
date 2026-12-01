// Caisses : état exposé pour les tests.
#ifndef PLUSOS_CAISSES_H
#define PLUSOS_CAISSES_H

#include "../game.h"

#define CA_W 12
#define CA_H 10
#define CA_UNDO 200

enum { CA_FLOOR = 0, CA_WALL = 1, CA_OUT = 2 };

struct caisses_state {
    uint8_t cell[CA_H][CA_W];        /* sol, mur ou dehors */
    bool goal[CA_H][CA_W];
    bool box[CA_H][CA_W];
    int w, h;
    int px, py;
    int level;                       /* 0 à CA_LEVELS - 1 */
    int moves, pushes;
    int done;                        /* niveaux réussis */
    struct { int8_t px, py, bx, by; } undo[CA_UNDO];
    int nundo;
    bool solved;                     /* niveau en cours réussi */
    bool over;                       /* tous les niveaux réussis */
};

extern int const CA_LEVELS;
extern char const *const ca_levels[];

struct caisses_state *caisses_state(void);
void caisses_load(int level);
/* Déplacement d'une case (pousse une caisse si besoin). Retourne true si
   le joueur a bougé. */
bool caisses_move(int dx, int dy);
bool caisses_undo(void);
bool caisses_is_solved(void);

#endif /* PLUSOS_CAISSES_H */
