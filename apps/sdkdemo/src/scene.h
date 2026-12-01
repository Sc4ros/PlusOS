// Démo PlusSDK : état et dessin d'une image (partagés avec les tests de rendu).
#ifndef SDKDEMO_SCENE_H
#define SDKDEMO_SCENE_H

#include <plus/plus.h>

struct demo_state {
    int x, y;              /* position du curseur */
    int frame;             /* numéro d'image (anime la scène) */
    int counter;           /* compteur sauvegardé dans PLUSOS.SAV */
    plus_key_t last_key;
    uint32_t frame_ms;     /* durée de la dernière image (0 dans les tests) */
    char const *status;    /* message en bas de l'écran, ou NULL */
};

void scene_init(struct demo_state *st);
/* Applique une touche à l'état. Retourne false si la démo doit quitter. */
bool scene_key(struct demo_state *st, plus_key_t key);
void scene_draw(struct demo_state const *st);

#endif /* SDKDEMO_SCENE_H */
