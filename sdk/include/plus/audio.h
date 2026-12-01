// PlusSDK : son (bouchon).
//
// La Graph Math+ n'a pas de haut-parleur connu accessible aux add-ins. Ces
// fonctions existent pour que les jeux puissent prévoir des sons ; elles ne
// font rien pour l'instant, sur toutes les plateformes.
#ifndef PLUS_AUDIO_H
#define PLUS_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline bool plus_audio_available(void) { return false; }
static inline void plus_audio_beep(uint16_t freq_hz, uint16_t ms)
{
    (void)freq_hz;
    (void)ms;
}

#ifdef __cplusplus
}
#endif

#endif /* PLUS_AUDIO_H */
