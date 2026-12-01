// PlusSDK : traductions.
//
// Les chaînes communes (boutons, messages du SDK) ont un identifiant
// PLUS_STR_* et sont traduites par plus_tr(). Pour les chaînes propres à un
// jeu, PLUS_TR("texte fr", "text en") choisit selon la langue courante.
// Toutes les chaînes sont en UTF-8 ; la police affiche les accents du français.
#ifndef PLUS_I18N_H
#define PLUS_I18N_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PLUS_LANG_FR = 0,
    PLUS_LANG_EN,
    PLUS_LANG_COUNT
} plus_lang_t;

/* Liste des chaînes communes : X(identifiant, français, anglais). */
#define PLUS_STRINGS(X) \
    X(OK,            "OK",                         "OK") \
    X(BACK,          "Retour",                     "Back") \
    X(YES,           "Oui",                        "Yes") \
    X(NO,            "Non",                        "No") \
    X(QUIT,          "Quitter",                    "Quit") \
    X(PAUSE,         "Pause",                      "Pause") \
    X(RESUME,        "Reprendre",                  "Resume") \
    X(PLAY,          "Jouer",                      "Play") \
    X(SCORE,         "Score",                      "Score") \
    X(BEST,          "Record",                     "Best") \
    X(GAME_OVER,     "Partie terminée",            "Game over") \
    X(SETTINGS,      "Réglages",                   "Settings") \
    X(LANGUAGE,      "Langue",                     "Language") \
    X(SAVE_ERROR,    "Échec de la sauvegarde",     "Save failed") \
    X(SAVE_CORRUPT,  "Sauvegarde abîmée",          "Damaged save") \
    X(SAVE_RESET_Q,  "Réinitialiser ce jeu ?",     "Reset this game?") \
    X(PRESS_KEY,     "Appuie sur une touche",      "Press any key")

typedef enum {
#define PLUS_STR_ENUM(id, fr, en) PLUS_STR_##id,
    PLUS_STRINGS(PLUS_STR_ENUM)
#undef PLUS_STR_ENUM
    PLUS_STR_COUNT
} plus_str_t;

void plus_i18n_set_lang(plus_lang_t lang);
plus_lang_t plus_i18n_lang(void);
/* Code court de la langue : "fr", "en". */
char const *plus_i18n_code(plus_lang_t lang);

/* Chaîne commune dans la langue courante (jamais NULL). */
char const *plus_tr(plus_str_t id);
/* Choisit entre deux traductions selon la langue courante. */
char const *plus_i18n_pick(char const *fr, char const *en);
#define PLUS_TR(fr, en) plus_i18n_pick((fr), (en))

#ifdef __cplusplus
}
#endif

#endif /* PLUS_I18N_H */
