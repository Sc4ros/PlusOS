// PlusOS : interface d'un petit jeu intégré au lanceur.
//
// Le lanceur fournit autour de chaque jeu les écrans communs : titre avec le
// record, pause (BACK), fin de partie, et la sauvegarde du meilleur score
// dans la section save_id de PLUSOS.SAV.
//
// Le jeu, lui, ne gère que la partie en cours. Son horloge (now_ms) part de 0
// au début de la partie et s'arrête pendant la pause.
#ifndef PLUSOS_GAME_H
#define PLUSOS_GAME_H

#include <plus/plus.h>

typedef struct {
    char const *save_id;              /* section du record, ex. "SNAKE" */
    char const *name_fr, *name_en;
    char const *help_fr, *help_en;    /* touches, affichées sur l'écran titre */
    /* Nouvelle partie. Le hasard est déjà initialisé (plus_rand). */
    void (*start)(void);
    /* Appui (repeat = false) ou répétition automatique (repeat = true). */
    void (*key)(plus_key_t key, bool repeat);
    /* Avance le jeu jusqu'à now_ms. Retourne true s'il faut redessiner. */
    bool (*step)(uint32_t now_ms);
    void (*draw)(void);
    int32_t (*score)(void);
    bool (*over)(void);
    /* Facultatif : true si la partie finie est gagnée (titre « Gagné ! »). */
    bool (*won)(void);
    /* Répétition des touches pendant la partie (0 = valeurs par défaut). */
    uint16_t repeat_first_ms, repeat_next_ms;
} plus_game_t;

extern plus_game_t const game_snake;
extern plus_game_t const game_2048;
extern plus_game_t const game_blocs;
extern plus_game_t const game_mines;
extern plus_game_t const game_morpion;
extern plus_game_t const game_aligne4;
extern plus_game_t const game_bricks;
extern plus_game_t const game_pong;
extern plus_game_t const game_envol;
extern plus_game_t const game_sudoku;
extern plus_game_t const game_memoire;
extern plus_game_t const game_dedale;
extern plus_game_t const game_cubes;
extern plus_game_t const game_orbite;
extern plus_game_t const game_caisses;
extern plus_game_t const game_solitaire;
extern plus_game_t const game_sauts;
/* tools/new_game.py : nouveaux jeux ci-dessus */

/* Barre du haut d'une partie : nom du jeu et score. */
void game_hud(char const *name, int32_t score);

#endif /* PLUSOS_GAME_H */
