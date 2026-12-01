// PlusSDK : clavier.
//
// Les jeux utilisent des touches abstraites PLUS_KEY_*, nommées d'après le
// clavier de la Graph Math+. Le HAL traduit les codes gint (ou les touches du
// PC) en PLUS_KEY_*. Sur Graph 90+E, MENU = HOME, EXIT = BACK, OPTN = TOOLS,
// VARS = VARIABLE ; F1 à F6 n'ont pas d'équivalent et ne sont pas utilisés.
//
// Deux façons de lire le clavier :
//  - par état : plus_input_update() une fois par image, puis plus_key_down(),
//    plus_key_pressed() et plus_key_released() ;
//  - par événements : plus_input_next(), qui inclut la répétition automatique.
#ifndef PLUS_INPUT_H
#define PLUS_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PLUS_KEY_NONE = 0,
    /* Navigation */
    PLUS_KEY_UP, PLUS_KEY_DOWN, PLUS_KEY_LEFT, PLUS_KEY_RIGHT,
    PLUS_KEY_OK, PLUS_KEY_BACK, PLUS_KEY_HOME,
    PLUS_KEY_TAB_PREV, PLUS_KEY_TAB_NEXT, PLUS_KEY_PAGE_UP, PLUS_KEY_PAGE_DOWN,
    PLUS_KEY_SETTINGS, PLUS_KEY_CATALOG, PLUS_KEY_TOOLS, PLUS_KEY_VARIABLE,
    /* Modificateurs et édition */
    PLUS_KEY_SHIFT, PLUS_KEY_ALPHA, PLUS_KEY_DEL, PLUS_KEY_AC, PLUS_KEY_EXE,
    /* Fonctions */
    PLUS_KEY_XOT, PLUS_KEY_FRAC, PLUS_KEY_SQRT, PLUS_KEY_POWER,
    PLUS_KEY_SQUARE, PLUS_KEY_EXPFUN, PLUS_KEY_COMMA,
    PLUS_KEY_SIN, PLUS_KEY_COS, PLUS_KEY_TAN, PLUS_KEY_LEFTP, PLUS_KEY_RIGHTP,
    /* Pavé numérique */
    PLUS_KEY_0, PLUS_KEY_1, PLUS_KEY_2, PLUS_KEY_3, PLUS_KEY_4,
    PLUS_KEY_5, PLUS_KEY_6, PLUS_KEY_7, PLUS_KEY_8, PLUS_KEY_9,
    PLUS_KEY_DOT, PLUS_KEY_EXP10, PLUS_KEY_NEG,
    PLUS_KEY_PLUS, PLUS_KEY_MINUS, PLUS_KEY_MUL, PLUS_KEY_DIV,
    PLUS_KEY_COUNT
} plus_key_t;

typedef enum {
    PLUS_EV_NONE = 0,
    PLUS_EV_DOWN,     /* appui */
    PLUS_EV_UP,       /* relâchement */
    PLUS_EV_REPEAT,   /* répétition automatique d'une touche maintenue */
} plus_event_type_t;

typedef struct {
    plus_event_type_t type;
    plus_key_t key;
    uint32_t time_ms;   /* horloge de plus_time_ms() */
} plus_event_t;

/* Lit les événements du HAL et met à jour l'état des touches.
   À appeler une fois par image avant plus_key_*(). */
void plus_input_update(void);

/* Touche enfoncée en ce moment. */
bool plus_key_down(plus_key_t k);
/* Touche enfoncée depuis le dernier plus_input_update(). */
bool plus_key_pressed(plus_key_t k);
/* Touche relâchée depuis le dernier plus_input_update(). */
bool plus_key_released(plus_key_t k);

/* Prochain événement (appuis, relâchements, répétitions), sans attendre.
   Retourne un événement PLUS_EV_NONE s'il n'y en a pas. */
plus_event_t plus_input_next(void);
/* Attend un appui (ou une répétition) et retourne la touche.
   timeout_ms = 0 : attente sans limite. Retourne PLUS_KEY_NONE si le délai
   est dépassé ou si la fermeture est demandée. */
plus_key_t plus_input_wait_key(uint32_t timeout_ms);
/* Vide la file d'événements et oublie les appuis en cours. */
void plus_input_clear(void);

/* Répétition automatique (par défaut : 400 ms puis toutes les 100 ms, flèches
   seulement). first_ms = 0 désactive la répétition. */
void plus_input_set_repeat(uint32_t first_ms, uint32_t next_ms, bool all_keys);

/* Fermeture demandée : fenêtre fermée sur PC, ou sortie d'urgence (voir
   <plus/sys.h>). Sur la calculatrice, c'est au programme de décider ce que
   fait HOME (voir plus_key_*). */
bool plus_input_quit_requested(void);

/* Nom lisible d'une touche (« OK », « 7 »...), pour les écrans d'aide. */
char const *plus_key_name(plus_key_t k);

/* Identifiant stable d'une touche, en ASCII ("UP", "EXE", "7"...), pour les
   fichiers de configuration. "NONE" pour PLUS_KEY_NONE. */
char const *plus_key_id(plus_key_t k);
/* Inverse de plus_key_id(), sans tenir compte des majuscules.
   Retourne PLUS_KEY_NONE si le nom est inconnu. */
plus_key_t plus_key_from_id(char const *id);

/* État physique de la touche en ce moment, y compris si elle était déjà
   enfoncée au lancement du programme. Sert au démarrage sûr. */
bool plus_input_held(plus_key_t k);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_INPUT_H */
