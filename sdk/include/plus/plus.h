// PlusSDK : en-tête principal.
//
// Un jeu PlusOS n'inclut que <plus/plus.h> et n'appelle jamais gint ni SDL
// directement. Le même code compile pour la calculatrice (.g3a) et pour PC.
#ifndef PLUS_PLUS_H
#define PLUS_PLUS_H

#include <plus/gfx.h>
#include <plus/input.h>
#include <plus/time.h>
#include <plus/fs.h>
#include <plus/save.h>
#include <plus/i18n.h>
#include <plus/audio.h>
#include <plus/sys.h>
#include <plus/ui.h>
#include <plus/fixed.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLUS_SDK_VERSION "0.2.0"

typedef enum {
    PLUS_PLATFORM_CALC = 0,   /* calculatrice (gint) */
    PLUS_PLATFORM_PC,         /* fenêtre SDL2 */
    PLUS_PLATFORM_HEADLESS,   /* sans fenêtre : tests et captures */
} plus_platform_t;

/* Initialise le SDK et le HAL. Retourne false en cas d'échec (pas de fenêtre...). */
bool plus_init(void);
/* Libère le HAL. Sur la calculatrice, le programme peut ensuite retourner à MPM. */
void plus_quit(void);

plus_platform_t plus_platform(void);
/* Nom lisible du modèle ou de la plateforme ("Graph Math+", "PC (SDL2)"...). */
char const *plus_platform_name(void);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_PLUS_H */
