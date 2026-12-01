// 2048 : état exposé pour les tests.
#ifndef PLUSOS_G2048_H
#define PLUSOS_G2048_H

#include "../game.h"

#define G2048_N 4

enum { G2048_UP, G2048_DOWN, G2048_LEFT, G2048_RIGHT };

/* Grille : exposants (0 = vide, 1 = 2, 2 = 4, 11 = 2048...). */
uint8_t (*g2048_grid(void))[G2048_N];
/* Glisse les tuiles. Retourne true si quelque chose a bougé (sans ajouter
   de tuile : c'est le rôle de la partie). */
bool g2048_slide(int dir);
/* true s'il reste un coup possible. */
bool g2048_can_move(void);
void g2048_set_score(int32_t score);

#endif /* PLUSOS_G2048_H */
