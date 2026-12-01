// Sudoku : état exposé pour les tests.
#ifndef PLUSOS_SUDOKU_H
#define PLUSOS_SUDOKU_H

#include "../game.h"

#define SUDOKU_GIVENS 32   /* chiffres donnés au départ (niveau moyen) */

struct sudoku_state {
    uint8_t grid[81];       /* 0 = vide */
    uint8_t solution[81];
    bool given[81];
    int cursor;
    uint32_t start_ms, now_ms;
    bool over, won;
};

struct sudoku_state *sudoku_state(void);
/* Nombre de solutions d'une grille, arrêté à limit. */
int sudoku_count_solutions(uint8_t const grid[81], int limit);
/* Crée une grille à solution unique avec environ givens chiffres. */
void sudoku_generate(int givens);
/* true si la case i contredit une autre case de sa ligne, colonne ou bloc. */
bool sudoku_conflict(uint8_t const grid[81], int i);

#endif /* PLUSOS_SUDOKU_H */
