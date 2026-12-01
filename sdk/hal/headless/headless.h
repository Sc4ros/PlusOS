// PlusSDK : commandes du HAL sans fenêtre (tests et captures uniquement).
#ifndef PLUS_HEADLESS_H
#define PLUS_HEADLESS_H

#include <plus/plus.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Ajoute un appui (down = true) ou un relâchement à la file du clavier. */
void plus_headless_push_key(plus_key_t key, bool down);
/* Appui puis relâchement. */
void plus_headless_tap(plus_key_t key);
/* Fait avancer l'horloge simulée. */
void plus_headless_advance(uint32_t ms);
/* Au-delà de ce temps d'attente sans touche, la fermeture est demandée. */
void plus_headless_set_idle_limit(uint32_t ms);
/* Dossier qui joue le rôle du stockage de la calculatrice. */
void plus_headless_set_data_dir(char const *dir);
unsigned plus_headless_present_count(void);
/* CRC32 du framebuffer (pour comparer un rendu à une référence). */
uint32_t plus_headless_fb_crc(void);
/* Capture au format PPM, agrandie scale fois. */
bool plus_headless_write_ppm(char const *path, int scale);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_HEADLESS_H */
