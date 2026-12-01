// Morpion : état exposé pour les tests.
#ifndef PLUSOS_MORPION_H
#define PLUSOS_MORPION_H

#include "../game.h"

enum { MP_EMPTY = 0, MP_PLAYER = 1, MP_CPU = 2 };
enum { MP_PLAYING, MP_CPU_WAIT, MP_RESULT };

struct morpion_state {
    uint8_t cell[9];
    int cursor;
    int phase;               /* MP_PLAYING, MP_CPU_WAIT, MP_RESULT */
    uint32_t cpu_at;         /* heure du coup de l'ordinateur */
    uint32_t now_ms;
    int round, wins, draws;
    int result;              /* gagnant de la manche : 0 nul, 1 joueur, 2 ordi */
    int line[3];             /* ligne gagnante, ou -1 */
    bool over;
};

struct morpion_state *morpion_state(void);
/* Gagnant du plateau : 0 personne, 1 joueur, 2 ordinateur, 3 plateau plein. */
int morpion_winner(uint8_t const cell[9], int line[3]);
/* Coup de l'ordinateur. mistakes = false : jeu parfait (tests). */
int morpion_cpu_move(uint8_t const cell[9], bool mistakes);

#endif /* PLUSOS_MORPION_H */
