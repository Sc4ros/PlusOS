// PlusSDK : sauvegardes.
//
// Toutes les données de PlusOS tiennent dans un seul fichier, PLUSOS.SAV,
// découpé en sections (une par jeu ou par module, identifiées par un nom de
// 11 caractères au plus). Le fichier est chargé en mémoire par
// plus_save_load(), modifié avec plus_save_put(), puis écrit par
// plus_save_commit().
//
// Format (voir docs/SAVE_FORMAT.md) : en-tête versionné, table des sections,
// CRC32 par section. L'écriture est atomique : on écrit PLUSOS.TMP, on le
// relit pour le vérifier, puis on remplace PLUSOS.SAV. Au chargement, un
// PLUSOS.TMP valide laissé par une coupure est récupéré.
//
// Une section dont le CRC est faux est « corrompue » : elle n'est jamais
// rendue au jeu et elle est conservée telle quelle (pour ne rien effacer sans
// accord) jusqu'à plus_save_reset() de cette seule section.
#ifndef PLUS_SAVE_H
#define PLUS_SAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLUS_SAVE_ID_MAX 11            /* caractères utiles d'un identifiant */
#define PLUS_SAVE_MAX_SECTIONS 32
#define PLUS_SAVE_MAX_BYTES (64 * 1024) /* taille maximale du fichier */

typedef enum {
    PLUS_SAVE_OK = 0,        /* fichier lu, tout est valide */
    PLUS_SAVE_NEW,           /* aucun fichier : sauvegarde vide */
    PLUS_SAVE_RECOVERED,     /* PLUSOS.SAV absent ou abîmé, PLUSOS.TMP récupéré */
    PLUS_SAVE_PARTIAL,       /* fichier lu, mais au moins une section est corrompue */
    PLUS_SAVE_BROKEN,        /* en-tête illisible : sauvegarde vide, fichier gardé */
    PLUS_SAVE_IO_ERROR,      /* erreur de lecture ou d'écriture */
} plus_save_status_t;

/* Choisit le fichier (par défaut "PLUSOS.SAV"). À appeler avant plus_save_load(). */
void plus_save_set_file(char const *name);

/* Charge le fichier en mémoire (remplace le contenu actuel). */
plus_save_status_t plus_save_load(void);

/* Copie la section id dans buf. Retourne sa taille, -1 si elle n'existe pas,
   -2 si buf est trop petit, -3 si elle est corrompue.
   *version reçoit la version de données choisie par le jeu (peut être NULL). */
long plus_save_get(char const *id, void *buf, size_t size, uint16_t *version);

/* Crée ou remplace une section en mémoire. Retourne false si l'identifiant est
   invalide, s'il n'y a plus de place, ou si le fichier dépasserait
   PLUS_SAVE_MAX_BYTES. */
bool plus_save_put(char const *id, uint16_t version, void const *data, size_t size);

/* Supprime une section (corrompue ou non) en mémoire. */
void plus_save_reset(char const *id);
/* Supprime toutes les sections en mémoire. */
void plus_save_reset_all(void);

bool plus_save_is_corrupt(char const *id);
/* Nombre de sections et accès par indice (pour le lanceur). */
int plus_save_count(void);
char const *plus_save_id(int index);

/* Écrit le fichier de façon atomique. */
plus_save_status_t plus_save_commit(void);

/* Taille qu'aurait le fichier s'il était écrit maintenant. */
size_t plus_save_file_size(void);

/* CRC32 (polynôme 0xEDB88320, comme zlib), utilisé par le format. */
uint32_t plus_crc32(uint32_t crc, void const *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_SAVE_H */
