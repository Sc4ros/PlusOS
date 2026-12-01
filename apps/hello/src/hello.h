// Hello Math+ : déclarations communes.
#ifndef HELLO_H
#define HELLO_H

#include <stdbool.h>

/* Couleurs de l'interface (RGB565). */
#define COL_BG      0xffff
#define COL_FG      0x0000
#define COL_ACCENT  0x2b9d   /* bleu-vert PlusOS */
#define COL_MUTED   0x7bef
#define COL_OK      0x05e0
#define COL_WARN    0xf800

/* Informations système lues au démarrage. */
struct sysinfo {
    char const *model;        /* "Graph Math+ / fx-CG100", ... */
    bool is_cg100;
    char os_version[11];      /* chaîne interne, ex. "02.00.0000" */
    int casiowin_api;         /* API choisie par gint (0 = générique CG50) */
    bool os_tested;           /* OS dans la liste testée de PlusOS */
    bool loaded_by_mpm;       /* gint a reçu les infos de chargement 'MPM0' */
};

void sysinfo_read(struct sysinfo *si);
/* Écrit les arènes mémoire de gint (taille, libre) à partir de la ligne y. */
int sysinfo_draw_ram(int x, int y);

/* Nom lisible d'un code de touche gint (jamais NULL). */
char const *key_name(int keycode, bool cg100);

/* Test du clavier guidé : demande chaque touche, puis propose d'écrire
   KEYS.TXT. Retourne quand l'utilisateur quitte. */
void keytest_guided(struct sysinfo const *si);
/* Test libre : affiche chaque événement. Quitter : maintenir BACK 1 s. */
void keytest_free(struct sysinfo const *si);

/* Petite aide d'affichage : titre en haut de l'écran. */
void ui_header(char const *title);
void ui_footer(char const *hint);

#endif
