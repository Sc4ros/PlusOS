// Blocs : état exposé pour les tests.
#ifndef PLUSOS_BLOCS_H
#define PLUSOS_BLOCS_H

#include "../game.h"

#define BLOCS_W 10
#define BLOCS_H 22          /* les 2 premières lignes sont cachées */
#define BLOCS_HIDDEN 2
#define BLOCS_TYPES 7

struct blocs_piece {
    int type;               /* 0 à 6 */
    int rot;                /* 0 à 3, sens horaire */
    int x, y;               /* coin haut-gauche de la boîte de la pièce */
};

struct blocs_state {
    uint8_t board[BLOCS_H][BLOCS_W];   /* 0 = vide, sinon type + 1 */
    struct blocs_piece cur;
    int next;
    uint8_t bag[BLOCS_TYPES];
    int bag_pos;
    int32_t score;
    int lines, level;
    uint32_t fall_next;                /* prochaine chute (ms) */
    bool over;
};

struct blocs_state *blocs_state(void);
/* Les 4 cases (x, y) d'une pièce, dans la grille. */
void blocs_cells(struct blocs_piece const *p, int out[4][2]);
bool blocs_fits(struct blocs_piece const *p);
bool blocs_move(int dx);
/* Rotation (+1 horaire, -1 anti-horaire), avec petits décalages si la
   pièce touche un bord. */
bool blocs_rotate(int dir);
/* Chute immédiate, puis la pièce se pose. Retourne le nombre de lignes. */
int blocs_hard_drop(void);
/* Supprime les lignes pleines et compte les points. Retourne leur nombre. */
int blocs_clear_lines(void);
/* Intervalle de chute du niveau courant (ms). */
uint32_t blocs_fall_interval(void);

#endif /* PLUSOS_BLOCS_H */
