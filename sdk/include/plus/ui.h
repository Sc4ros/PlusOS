// PlusSDK : éléments d'interface communs (thème, barres, listes, boîtes).
//
// Le lanceur et les jeux partagent ces éléments pour garder le même style.
// Tout est dessiné dans la zone sûre de 384 x 216 (PLUS_SAFE_*).
#ifndef PLUS_UI_H
#define PLUS_UI_H

#include <plus/gfx.h>
#include <plus/input.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    plus_color_t bg;          /* fond */
    plus_color_t fg;          /* texte */
    plus_color_t muted;       /* texte secondaire */
    plus_color_t accent;      /* couleur principale */
    plus_color_t accent_fg;   /* texte sur la couleur principale */
    plus_color_t bar_bg;      /* barre du haut */
    plus_color_t bar_fg;
    plus_color_t panel;       /* tuiles, boîtes */
    plus_color_t panel_sel;   /* tuile ou ligne sélectionnée */
    plus_color_t border;
    plus_color_t danger;      /* erreurs, actions destructrices */
} plus_theme_t;

/* Thème utilisé par les fonctions plus_ui_*. Le pointeur doit rester valable.
   NULL rétablit le thème clair par défaut. */
void plus_ui_set_theme(plus_theme_t const *theme);
plus_theme_t const *plus_ui_theme(void);

/* Hauteur de la barre du haut et de la ligne d'aide du bas. */
#define PLUS_UI_BAR_H 18
#define PLUS_UI_HINT_H 12
/* Zone utile entre les deux. */
#define PLUS_UI_TOP (PLUS_UI_BAR_H + 2)
#define PLUS_UI_BOTTOM (PLUS_SAFE_Y + PLUS_SAFE_H - PLUS_UI_HINT_H)

/* Efface l'écran avec le fond du thème. */
void plus_ui_clear(void);
/* Barre du haut : titre à gauche, texte libre à droite (NULL pour rien). */
void plus_ui_bar(char const *title, char const *right);
/* Ligne d'aide en bas de l'écran (« OK choisir  BACK retour »). */
void plus_ui_hint(char const *text);

/* Texte coupé aux espaces pour tenir dans w pixels. Retourne la hauteur
   utilisée. */
int plus_ui_text_wrap(int x, int y, int w, plus_color_t fg, char const *text);

/* Boîte centrée avec un titre et un texte (message, confirmation). L'écran
   derrière est assombri. */
void plus_ui_dialog(char const *title, char const *text, char const *hint);
/* Assombrit tout l'écran d'un quart (fond d'une boîte de dialogue). */
void plus_ui_dim(void);

/* --- Liste verticale --- */

typedef struct {
    int count;     /* nombre de lignes */
    int sel;       /* ligne sélectionnée */
    int top;       /* première ligne visible */
    int visible;   /* lignes visibles à la fois */
} plus_ui_list_t;

typedef enum {
    PLUS_UI_NONE = 0,   /* touche ignorée */
    PLUS_UI_MOVED,      /* sélection changée */
    PLUS_UI_CHOSEN,     /* OK ou EXE sur la ligne sélectionnée */
    PLUS_UI_LEFT,       /* ← sur la ligne (changer une valeur) */
    PLUS_UI_RIGHT,      /* → sur la ligne */
    PLUS_UI_BACK,       /* BACK */
} plus_ui_action_t;

void plus_ui_list_init(plus_ui_list_t *list, int count, int visible);
/* ↑ ↓ (avec retour au début), PAGE ▲ ▼, OK/EXE, ← →, BACK. */
plus_ui_action_t plus_ui_list_key(plus_ui_list_t *list, plus_key_t key);

/* Texte d'une ligne : libellé à gauche, valeur à droite (NULL pour rien). */
typedef void (*plus_ui_item_fn)(int index, char const **label,
    char const **value, void *ctx);

#define PLUS_UI_ROW_H 15
/* Dessine les lignes visibles dans la zone (x, y, w), avec une barre de
   défilement si besoin. */
void plus_ui_list_draw(plus_ui_list_t const *list, int x, int y, int w,
    plus_ui_item_fn item, void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_UI_H */
