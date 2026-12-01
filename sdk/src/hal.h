// PlusSDK : interface interne entre le cœur portable et le HAL.
//
// Chaque HAL (hal/gint, hal/sdl, hal/headless) implémente ces fonctions.
// Le reste du SDK (dessin, clavier, sauvegardes, traductions) est commun.
#ifndef PLUS_HAL_H
#define PLUS_HAL_H

#include <plus/plus.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Événement brut : une touche abstraite enfoncée ou relâchée. */
struct hal_key_event {
    plus_key_t key;
    bool down;
};

bool hal_init(void);
void hal_quit(void);
plus_platform_t hal_platform(void);
char const *hal_platform_name(void);

/* Framebuffer PLUS_W x PLUS_H. Son contenu est conservé après hal_present(). */
plus_color_t *hal_framebuffer(void);
void hal_present(void);

/* Retourne true et remplit ev s'il y a un événement en attente. */
bool hal_poll_key(struct hal_key_event *ev);
/* Attend un peu (au plus quelques ms) qu'il se passe quelque chose. */
void hal_idle(void);
bool hal_quit_requested(void);

uint32_t hal_time_ms(void);
void hal_sleep_ms(uint32_t ms);

/* Chemin complet d'un fichier du stockage utilisateur.
   Retourne false si le nom est trop long pour out. */
bool hal_fs_path(char const *name, char *out, size_t out_size);

#endif /* PLUS_HAL_H */
