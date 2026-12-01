// Mémoire : état exposé pour les tests.
#ifndef PLUSOS_MEMOIRE_H
#define PLUSOS_MEMOIRE_H

#include "../game.h"

#define MEM_MAX 64

enum { MEM_SHOW, MEM_INPUT, MEM_GOOD };

struct memoire_state {
    uint8_t seq[MEM_MAX];    /* 0 haut, 1 droite, 2 bas, 3 gauche */
    int len;                 /* longueur de la séquence en cours */
    int pos;                 /* position (affichage ou saisie) */
    int phase;
    uint32_t phase_at;       /* début de l'étape en cours */
    int lit;                 /* touche allumée, ou -1 */
    uint32_t lit_until;
    uint32_t now_ms;
    int best_len;            /* plus longue séquence réussie */
    bool over;
};

struct memoire_state *memoire_state(void);
/* Le joueur appuie sur la touche pad (0 à 3). */
void memoire_press(int pad);

#endif /* PLUSOS_MEMOIRE_H */
