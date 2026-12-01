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

/* État physique d'une touche, même si son appui a eu lieu avant le
   lancement (démarrage sûr). */
bool hal_key_held(plus_key_t key);
/* Sortie d'urgence. Sur la calculatrice, ne revient pas : le programme se
   termine comme s'il sortait de main(), sans rien écrire. Ailleurs, la
   fermeture est seulement demandée (hal_quit_requested). */
void hal_emergency_exit(void);
/* Heure locale. Retourne false si l'horloge n'est pas disponible. */
bool hal_clock(int *hours, int *minutes);
/* Mémoire libre pour malloc, en octets, ou -1 si elle est inconnue. */
int32_t hal_mem_free(void);
/* Version de l'OS ("02.00.0000" sur la calculatrice), jamais NULL. */
char const *hal_os_version(void);
/* Appelle cb pour chaque élément à la racine du stockage utilisateur
   (taille -1 pour un dossier). Sur la calculatrice, doit être appelée dans
   un groupe plus_fs_batch(). Retourne false si la liste est impossible. */
bool hal_fs_list(void (*cb)(char const *name, long size, bool dir, void *ctx),
    void *ctx);

#endif /* PLUS_HAL_H */
