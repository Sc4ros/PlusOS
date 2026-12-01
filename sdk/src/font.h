// PlusSDK : police bitmap (interne).
#ifndef PLUS_SDK_FONT_INTERNAL_H
#define PLUS_SDK_FONT_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

/* 8 lignes de 5 bits (bit 4 = colonne de gauche). Jamais NULL : un caractère
   inconnu donne le glyphe de '?'. */
uint8_t const *font_glyph(uint32_t code);
bool font_has_glyph(uint32_t code);

/* Décode un caractère UTF-8 et avance *s. Une séquence invalide donne '?'.
   Ne pas appeler sur le '\0' final. */
uint32_t utf8_next(char const **s);

#endif /* PLUS_SDK_FONT_INTERNAL_H */
