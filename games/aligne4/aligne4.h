// Aligne 4 : état exposé pour les tests.
#ifndef PLUSOS_ALIGNE4_H
#define PLUSOS_ALIGNE4_H

#include "../game.h"

#define A4_COLS 7
#define A4_ROWS 6

enum { A4_EMPTY = 0, A4_PLAYER = 1, A4_CPU = 2 };
enum { A4_PLAYING, A4_FALLING, A4_CPU_WAIT, A4_RESULT };

struct aligne4_state {
    uint8_t cell[A4_ROWS][A4_COLS];   /* ligne 0 = en haut */
    int cursor;                       /* colonne choisie */
    int phase;
    int fall_col, fall_row, fall_who; /* pion qui tombe */
    uint32_t fall_start, cpu_at, now_ms;
    int round, wins, draws;
    int result;                       /* 0 nul, 1 joueur, 2 ordinateur */
    int win[4][2];                    /* cases gagnantes (ligne, colonne) */
    bool has_win;
    bool over;
};

struct aligne4_state *aligne4_state(void);
/* Ligne où tomberait un pion dans col, ou -1 si la colonne est pleine. */
int aligne4_drop_row(uint8_t const cell[A4_ROWS][A4_COLS], int col);
/* Gagnant : 0 personne, 1 joueur, 2 ordinateur, 3 plateau plein. */
int aligne4_winner(uint8_t const cell[A4_ROWS][A4_COLS], int win[4][2]);
/* Colonne choisie par l'ordinateur (recherche à profondeur depth). */
int aligne4_cpu_move(uint8_t const cell[A4_ROWS][A4_COLS], int depth);

#endif /* PLUSOS_ALIGNE4_H */
