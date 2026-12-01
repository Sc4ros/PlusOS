// PlusSDK : fichiers.
//
// Chemins relatifs à la racine du stockage utilisateur : "PLUSOS.SAV" désigne
// \\fls0\PLUSOS.SAV sur la calculatrice, et <dossier de données>/PLUSOS.SAV
// sur PC. Pas de sous-dossiers pour l'instant. Noms en 8.3 majuscules
// conseillés (compatibles avec le stockage Casio).
//
// Le SDK n'écrit que dans le stockage utilisateur, jamais dans la flash de l'OS.
#ifndef PLUS_FS_H
#define PLUS_FS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Lit tout un fichier dans buf (au plus size octets).
   Retourne le nombre d'octets lus, ou -1 si le fichier n'existe pas ou en cas
   d'erreur. Si le fichier est plus gros que buf, retourne -2. */
long plus_fs_read(char const *name, void *buf, size_t size);
/* Taille d'un fichier, ou -1 s'il n'existe pas. */
long plus_fs_size(char const *name);
/* Écrit (remplace) tout un fichier. Retourne true si tout s'est bien passé. */
bool plus_fs_write(char const *name, void const *data, size_t size);
bool plus_fs_exists(char const *name);
/* Groupe plusieurs opérations sur les fichiers : fn(ctx) s'exécute en une
   seule fois, et les plus_fs_* appelés dedans ne refont pas de bascule.
   Sur la calculatrice, chaque groupe est une bascule vers l'OS
   (gint_world_switch), obligatoire pour toucher aux fichiers ; on en fait
   le moins possible. Retourne ce que retourne fn. */
int plus_fs_batch(int (*fn)(void *ctx), void *ctx);
/* Nombre de bascules faites depuis le lancement (journal, tests). */
unsigned plus_fs_switch_count(void);

/* Un élément de la racine du stockage. */
typedef struct {
    char name[32];
    long size;          /* octets, -1 pour un dossier */
    bool dir;
} plus_fs_entry_t;

/* Liste la racine du stockage, triée par nom (au plus max éléments).
   Retourne le nombre d'éléments, ou -1 si la liste est impossible. */
int plus_fs_list(plus_fs_entry_t *out, int max);

/* Supprime un fichier. Retourne true s'il n'existe plus après l'appel. */
bool plus_fs_remove(char const *name);
/* Renomme un fichier (la destination ne doit pas exister). */
bool plus_fs_rename(char const *from, char const *to);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_FS_H */
