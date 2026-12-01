// PlusSDK : temps.
//
// Sur la calculatrice, l'horloge vient du RTC (128 Hz) : la résolution est
// d'environ 8 ms. Sur PC, elle vient de SDL ; en mode sans fenêtre (tests),
// elle est simulée et n'avance que par plus_time_sleep_ms().
#ifndef PLUS_TIME_H
#define PLUS_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Millisecondes écoulées depuis plus_init(). Reboucle après environ 49 jours. */
uint32_t plus_time_ms(void);
/* Pause (le processeur dort si le HAL le permet). */
void plus_time_sleep_ms(uint32_t ms);

/* Cadence d'images : appeler plus_frame_wait() à la fin de chaque image.
   La fonction attend que 1000/fps ms se soient écoulées depuis l'image
   précédente et retourne la durée réelle de l'image en ms. */
void plus_frame_set_fps(int fps);
uint32_t plus_frame_wait(void);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_TIME_H */
