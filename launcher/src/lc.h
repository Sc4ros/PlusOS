// Lanceur PlusOS : types et fonctions partagés entre les écrans.
//
// Le lanceur est une pile d'écrans. Chaque écran reçoit les touches, se
// dessine, et peut s'animer (tick). Le cœur (nav.c) ne redessine que si un
// écran l'a demandé : la calculatrice dort le reste du temps.
#ifndef PLUSOS_LC_H
#define PLUSOS_LC_H

#include <plus/plus.h>
#include "game.h"

#define PLUSOS_VERSION "0.1.0"

/* --- Écrans et navigation (nav.c) --- */

typedef struct lc_screen {
    void (*enter)(void);                     /* à l'ouverture (facultatif) */
    void (*leave)(void);                     /* à la fermeture (facultatif) */
    void (*key)(plus_event_t const *ev);     /* appuis et répétitions */
    void (*draw)(void);
    /* Appelé à chaque image ; retourne true pour redessiner (facultatif). */
    bool (*tick)(uint32_t now_ms);
    /* true : l'écran reçoit aussi HOME et les relâchements (test du clavier). */
    bool raw_keys;
} lc_screen_t;

void nav_push(lc_screen_t const *s);
void nav_pop(void);
/* Remplace l'écran du dessus. */
void nav_replace(lc_screen_t const *s);
/* Revient à l'écran d'accueil (le bas de la pile). */
void nav_home(void);
lc_screen_t const *nav_top(void);
/* Dessine l'écran situé sous celui en cours (fond d'une boîte de dialogue). */
void nav_draw_under(void);
int nav_depth(void);
/* Demande un nouveau dessin à la prochaine image. */
void nav_dirty(void);
/* Quitte PlusOS (retour au menu Casio). */
void nav_quit(void);
/* Termine la transition en cours (tests, captures). */
void nav_settle(void);

/* Cœur du lanceur, utilisé par main.c et par les tests. */
void launcher_init(bool safe_boot);
void launcher_event(plus_event_t const *ev);
/* Anime et redessine si besoin. Retourne true si une image a été affichée. */
bool launcher_frame(void);
bool launcher_done(void);
void launcher_run(bool safe_boot);
/* Images affichées par seconde (mode développeur). */
int launcher_fps(void);

/* --- Réglages (config.c) --- */

enum {
    LC_UNLOCK_THEMES = 1,   /* thèmes cachés */
    LC_UNLOCK_BONUS = 2,    /* jeux bonus */
};

struct lc_settings {
    uint8_t lang;        /* plus_lang_t */
    uint8_t theme;       /* indice dans themes.c */
    uint8_t boot_anim;   /* animation de démarrage */
    uint8_t dev_mode;    /* FPS et mémoire dans la barre du haut */
    uint8_t unlocked;    /* LC_UNLOCK_* */
    uint8_t last_cat;    /* dernière catégorie ouverte */
};

extern struct lc_settings settings;

/* Section de PLUSOS.SAV qui garde les réglages. */
#define LC_SAVE_ID "LAUNCHER"
#define LC_SAVE_VERSION 1

void settings_defaults(struct lc_settings *s);
/* Lit les réglages depuis la sauvegarde déjà chargée ; défauts sinon. */
void settings_load(void);
/* Écrit les réglages dans PLUSOS.SAV. Retourne false en cas d'erreur. */
bool settings_save(void);
/* N'écrit que si les réglages ont changé depuis le chargement. */
bool settings_save_if_changed(void);
/* Applique la langue et le thème. */
void settings_apply(void);

/* Code secret (PLUSOS.CFG). */
#define LC_CODE_MAX 16
#define LC_CODE_MIN 4
#define LC_CFG_FILE "PLUSOS.CFG"

struct lc_code {
    plus_key_t keys[LC_CODE_MAX];
    int len;
};

extern struct lc_code secret_code;

void code_default(struct lc_code *c);
/* Lit "secret = UP UP DOWN ..." dans un texte de configuration. Retourne
   false (et laisse c intact) si la ligne est absente ou invalide. */
bool config_parse(char const *text, struct lc_code *c);
/* Lit PLUSOS.CFG s'il existe, sinon garde le code par défaut. */
void config_load(void);
/* Jeux masqués : "hide = SNAKE 2048 ..." (identifiants de sauvegarde,
   sans tenir compte de la casse). La liste est rangée sous la forme
   " SNAKE 2048 " dans out ; retourne le nombre de jeux lus. */
#define LC_HIDE_MAX 256
extern char hidden_games[LC_HIDE_MAX];
int config_parse_hide(char const *text, char *out, size_t size);
bool config_hidden(char const *save_id);
/* true si les dernières touches de history (n touches) forment le code. */
bool code_matches(struct lc_code const *c, plus_key_t const *history, int n);

/* --- Thèmes (themes.c) --- */

typedef struct {
    char const *name_fr, *name_en;
    bool hidden;              /* visible après déblocage */
    plus_theme_t colors;
} lc_theme_t;

int theme_count(void);
lc_theme_t const *theme_get(int index);
bool theme_available(int index);
/* Thème suivant (dir = +1) ou précédent (-1) parmi ceux disponibles. */
int theme_cycle(int index, int dir);

/* --- Catalogue (catalog.c) --- */

enum { CAT_GAMES, CAT_COURSES, CAT_TOOLS, CAT_SETTINGS, CAT_COUNT };

enum lc_icon {
    ICON_DEMO, ICON_STARS, ICON_INFO, ICON_LANG, ICON_THEME, ICON_ANIM,
    ICON_CODE, ICON_SAVE, ICON_KEYS, ICON_SCREEN,
    ICON_SNAKE, ICON_2048, ICON_BLOCS, ICON_MINES, ICON_MORPION, ICON_ALIGNE4,
    ICON_BRICKS, ICON_PONG, ICON_ENVOL, ICON_SUDOKU, ICON_MEMOIRE,
    ICON_COURSE_MATH, ICON_COURSE_PHYS, ICON_CHRONO, ICON_TIMER, ICON_CONVERT,
    ICON_FILES, ICON_DEDALE, ICON_CUBES, ICON_ORBITE, ICON_CAISSES, ICON_SOLITAIRE,
    ICON_SAUTS,
};

typedef struct {
    char const *name_fr, *name_en;
    uint8_t cat;
    uint8_t icon;
    uint8_t unlock;              /* 0, ou LC_UNLOCK_* nécessaire */
    void (*open)(void);
    /* Valeur affichée sous le nom (réglage courant), ou NULL. */
    char const *(*value)(void);
    /* Jeu ouvert par la tuile (record affiché), ou NULL. */
    plus_game_t const *game;
} lc_app_t;

char const *cat_name(int cat);
/* Applis visibles d'une catégorie. Retourne leur nombre. */
int catalog_list(int cat, lc_app_t const **out, int max);
void icon_draw(int icon, int cx, int cy, bool selected);
/* Icône agrandie scale fois (2 ou 3), centrée sur (cx, cy). */
void icon_draw_scaled(int icon, int cx, int cy, int scale);
/* Tuile du catalogue qui ouvre ce jeu, ou NULL. */
lc_app_t const *catalog_find_game(plus_game_t const *g);

/* --- Écrans --- */

extern lc_screen_t const screen_boot;
extern lc_screen_t const screen_home;
extern lc_screen_t const screen_secret;
extern lc_screen_t const screen_code;
extern lc_screen_t const screen_saves;
extern lc_screen_t const screen_about;
extern lc_screen_t const screen_keytest;
extern lc_screen_t const screen_screentest;
extern lc_screen_t const screen_logs;
extern lc_screen_t const screen_demo;
extern lc_screen_t const screen_stars;
extern lc_screen_t const screen_message;
extern lc_screen_t const screen_confirm;
extern lc_screen_t const screen_game;
extern lc_screen_t const screen_chrono;
extern lc_screen_t const screen_timer;
extern lc_screen_t const screen_convert;
extern lc_screen_t const screen_files;

/* Outils (tools.c), exposés pour les tests. */
uint32_t chrono_elapsed(void);
double conv_value(int cat, int from, int to, double v);
void conv_format(double v, char *buf, size_t size);
/* Remet les outils à zéro (démarrage de PlusOS). */
void tools_reset(void);

/* Ouvre un petit jeu (écran titre, partie, pause, record). */
void lc_open_game(plus_game_t const *g);
/* Record enregistré d'un jeu (0 s'il n'y en a pas). */
int32_t lc_game_best(plus_game_t const *g);
/* Termine tout de suite les animations de l'interface (tests, captures). */
void lc_settle(void);

/* --- Cours (courses.c, courses_data.c produit par tools/pmd2c.py) --- */

typedef struct {
    char const *id;
    char const *title;
    uint8_t icon;
    char const *level;     /* « 3e », « 2de », « 1re » ou « Tle » */
    char const *text;      /* fiche au format .pmd */
} lc_course_t;

extern lc_course_t const lc_courses[];
extern int const lc_course_count;
extern lc_screen_t const screen_course;

#define LC_COURSES_MAX 64
/* Ouvre la fiche i, à la position où on l'avait laissée. */
void lc_open_course(int i);
/* Pourcentage lu de la fiche i (0 à 100), ou -1 si jamais ouverte. */
int lc_course_progress(int i);
/* Tuiles de l'onglet Cours. */
int courses_list(lc_app_t const **out, int max);
/* Termine le défilement en cours (lc_settle). */
void lc_course_settle(void);

/* Barre du haut commune : titre, puis l'heure ou les infos développeur. */
void lc_bar(char const *title);
/* Ajoute un message à la file affichée par screen_message. */
void lc_message(char const *title, char const *text);
/* Ouvre une confirmation ; yes() est appelé si on répond Oui. */
void lc_confirm(char const *title, char const *text, void (*yes)(void));
/* Ouvre le menu secret (code correct). */
void lc_open_secret(void);

/* État de la sauvegarde au démarrage (pour l'écran Sauvegardes). */
extern plus_save_status_t lc_save_status;

#endif /* PLUSOS_LC_H */
