// PlusSDK : informations système, journal et sortie d'urgence.
#ifndef PLUS_SYS_H
#define PLUS_SYS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Heure locale (RTC sur la calculatrice). Retourne false si elle n'est pas
   disponible (tests sans fenêtre). */
bool plus_sys_clock(int *hours, int *minutes);

/* Mémoire libre pour malloc, en octets, ou -1 si elle est inconnue. */
int32_t plus_sys_mem_free(void);

/* Version de l'OS Casio ("02.00.0000"), ou le nom du système sur PC. */
char const *plus_sys_os_version(void);
/* true si cette version d'OS a été testée avec PlusOS (toujours true sur PC). */
bool plus_sys_os_tested(void);

/* --- Nombres pseudo-aléatoires (xorshift32, rapide et reproductible) --- */
void plus_rand_seed(uint32_t seed);
uint32_t plus_rand(void);
/* Entier dans [0, n). Retourne 0 si n vaut 0. */
uint32_t plus_rand_range(uint32_t n);

/* --- Journal en mémoire (mode développeur) --- */
/* Les 32 dernières lignes sont gardées, tronquées à 47 caractères. Rien n'est
   écrit dans le stockage. */
#define PLUS_LOG_LINES 32
#define PLUS_LOG_WIDTH 48

void plus_log(char const *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 1, 2)))
#endif
    ;
int plus_log_count(void);
/* Ligne i du journal, 0 = la plus ancienne encore gardée. */
char const *plus_log_line(int i);
void plus_log_clear(void);

/* --- Sortie d'urgence --- */
/* Maintenir SHIFT et ALPHA, puis appuyer sur AC : PlusOS se ferme aussitôt
   et rend la main au menu Casio, sans rien écrire (les sauvegardes déjà
   faites restent intactes grâce à l'écriture atomique).
   La combinaison est surveillée à chaque lecture du clavier
   (plus_input_update, plus_input_next, plus_input_wait_key). Un programme figé
   qui ne lit plus le clavier ne la voit pas : il reste le bouton RESTART au
   dos de la calculatrice. */
bool plus_emergency_requested(void);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_SYS_H */
