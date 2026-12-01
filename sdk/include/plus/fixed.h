// PlusSDK : calcul à virgule fixe pour la 3D.
//
// La Graph Math+ n'a pas d'unité de calcul flottant : les jeux 3D utilisent
// des entiers. Un angle est un entier de 0 à 1023 (un tour complet) ; sinus
// et cosinus sont donnés en Q14 (16384 = 1).
#ifndef PLUS_FIXED_H
#define PLUS_FIXED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLUS_ANGLES 1024
#define PLUS_Q14 16384

int32_t plus_sin(int angle);
int32_t plus_cos(int angle);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_FIXED_H */
