// Solitaire : état exposé pour les tests.
#ifndef PLUSOS_SOLITAIRE_H
#define PLUSOS_SOLITAIRE_H

#include "../game.h"

#define SO_COLS 7
#define SO_MAXCOL 20

/* Une carte : 0 à 51. Valeur = c % 13 (0 = as, 12 = roi). Couleur = c / 13 :
   0 pique, 1 cœur, 2 carreau, 3 trèfle (cœur et carreau sont rouges). */
enum { SO_STOCK, SO_WASTE, SO_F0, SO_F1, SO_F2, SO_F3, SO_T0 };   /* T0..T6 = 6..12 */

struct solitaire_state {
    int8_t stock[52], waste[52];
    int nstock, nwaste;
    int8_t found[4];                 /* valeur du sommet de chaque fondation, -1 vide */
    int8_t tab[SO_COLS][SO_MAXCOL];
    int ntab[SO_COLS], down[SO_COLS];   /* cartes, dont face cachée */
    int cursor;                      /* pile visée (SO_STOCK à SO_T0 + 6) */
    int depth;                       /* cartes prises dans une colonne (1 = la dernière) */
    int held;                        /* pile d'origine de la main, ou -1 */
    int held_n;                      /* nombre de cartes en main */
    int32_t score;
    bool over;
};

struct solitaire_state *solitaire_state(void);
void solitaire_deal(void);
/* Peut-on poser la carte c sur la colonne t / la fondation f ? */
bool solitaire_fits_tab(int c, int t);
bool solitaire_fits_found(int c, int f);
/* Pioche une carte (ou retourne la défausse quand la pioche est vide). */
void solitaire_draw(void);
/* Déplace n cartes de la pile from vers la pile to. Retourne true si permis. */
bool solitaire_move(int from, int n, int to);
/* Envoie la carte du dessus de from sur une fondation si possible. */
bool solitaire_auto(int from);

#endif /* PLUSOS_SOLITAIRE_H */
