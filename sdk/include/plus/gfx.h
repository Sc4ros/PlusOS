// PlusSDK : graphismes.
//
// Le rendu est fait en C portable dans un framebuffer RGB565 de PLUS_W x
// PLUS_H pixels fourni par le HAL : le résultat est identique au pixel près
// sur la calculatrice (gint) et sur PC (SDL2 ou mode sans fenêtre).
// Le contenu du framebuffer est conservé après plus_gfx_present().
#ifndef PLUS_GFX_H
#define PLUS_GFX_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Taille de l'écran exposé par gint sur Graph Math+ et Graph 90+E. */
#define PLUS_W 396
#define PLUS_H 224

/* Zone sûre de 384 x 216, centrée : c'est la zone de l'OS Casio. Tant que le
   test d'écran de la phase 2 n'a pas confirmé que les bords sont visibles,
   le texte important reste dans cette zone. */
#define PLUS_SAFE_W 384
#define PLUS_SAFE_H 216
#define PLUS_SAFE_X ((PLUS_W - PLUS_SAFE_W) / 2)
#define PLUS_SAFE_Y ((PLUS_H - PLUS_SAFE_H) / 2)

typedef uint16_t plus_color_t;

/* Couleur RGB565 à partir de composantes 8 bits. */
#define PLUS_RGB(r, g, b) ((plus_color_t)( \
    (((unsigned)(r) & 0xf8) << 8) | (((unsigned)(g) & 0xfc) << 3) | \
    (((unsigned)(b) & 0xf8) >> 3)))

#define PLUS_BLACK  ((plus_color_t)0x0000)
#define PLUS_WHITE  ((plus_color_t)0xffff)
#define PLUS_RED    ((plus_color_t)0xf800)
#define PLUS_GREEN  ((plus_color_t)0x07e0)
#define PLUS_BLUE   ((plus_color_t)0x001f)
#define PLUS_GRAY   ((plus_color_t)0x8410)

/* Pas de couleur : pour un fond de texte transparent. */
#define PLUS_NONE   (-1)

/* --- Framebuffer --- */

/* Pointeur vers le framebuffer courant (PLUS_W * PLUS_H pixels, ligne par ligne). */
plus_color_t *plus_gfx_framebuffer(void);
/* Envoie le framebuffer à l'écran. */
void plus_gfx_present(void);

/* --- Découpage (clipping) --- */

/* Limite le dessin au rectangle donné (coupé aux bords de l'écran). */
void plus_gfx_clip(int x, int y, int w, int h);
/* Rétablit le découpage sur tout l'écran. */
void plus_gfx_clip_reset(void);

/* --- Primitives --- */

void plus_gfx_clear(plus_color_t c);
void plus_gfx_pixel(int x, int y, plus_color_t c);
/* Couleur d'un pixel, ou 0 hors de l'écran. */
plus_color_t plus_gfx_get_pixel(int x, int y);
void plus_gfx_hline(int x1, int x2, int y, plus_color_t c);
void plus_gfx_vline(int x, int y1, int y2, plus_color_t c);
void plus_gfx_line(int x1, int y1, int x2, int y2, plus_color_t c);
/* Rectangle plein de w x h pixels dont le coin haut-gauche est (x, y). */
void plus_gfx_fill_rect(int x, int y, int w, int h, plus_color_t c);
/* Contour d'un rectangle, épaisseur 1. */
void plus_gfx_rect(int x, int y, int w, int h, plus_color_t c);
void plus_gfx_circle(int cx, int cy, int r, plus_color_t c);
void plus_gfx_fill_circle(int cx, int cy, int r, plus_color_t c);
/* Rectangle aux coins arrondis de rayon r (plein ou contour). */
void plus_gfx_fill_round_rect(int x, int y, int w, int h, int r, plus_color_t c);
void plus_gfx_round_rect(int x, int y, int w, int h, int r, plus_color_t c);
/* Mélange de deux couleurs : k = 0 donne a, k = 256 donne b. */
plus_color_t plus_color_mix(plus_color_t a, plus_color_t b, int k);
/* Dégradé vertical de top (en haut) à bottom (en bas). */
void plus_gfx_gradient_v(int x, int y, int w, int h, plus_color_t top, plus_color_t bottom);

/* --- Images --- */

struct plus_image {
    int16_t w, h;
    /* Couleur à ne pas dessiner, ou PLUS_NONE pour une image opaque. */
    int32_t transparent;
    plus_color_t const *pixels;   /* w * h pixels, ligne par ligne */
};

void plus_gfx_image(int x, int y, struct plus_image const *img);
/* Partie (sx, sy, w, h) d'une image, par exemple une case d'une planche de sprites. */
void plus_gfx_subimage(int x, int y, struct plus_image const *img,
    int sx, int sy, int w, int h);

/* --- Texte --- */
/* Police bitmap originale de PlusOS : cases de 6 x 9 pixels (glyphes 5 x 7
   plus une ligne pour les jambages). Chaînes en UTF-8 : ASCII et les lettres
   accentuées du français. Un caractère inconnu s'affiche comme '?'. */

#define PLUS_FONT_W 6
#define PLUS_FONT_H 9

enum {
    PLUS_ALIGN_LEFT = 0,
    PLUS_ALIGN_CENTER = 1,
    PLUS_ALIGN_RIGHT = 2,
};

struct plus_text_style {
    plus_color_t fg;
    int32_t bg;          /* PLUS_NONE = fond transparent */
    uint8_t align;       /* PLUS_ALIGN_* (horizontal, par rapport à x) */
    uint8_t scale;       /* 1, 2 ou 3 (0 est lu comme 1) */
};

/* Texte simple, aligné à gauche, fond transparent. Les '\n' passent à la ligne. */
void plus_text(int x, int y, plus_color_t fg, char const *str);
void plus_text_ex(int x, int y, struct plus_text_style const *style, char const *str);
/* Comme printf. Le résultat est tronqué à 255 octets. */
void plus_textf(int x, int y, plus_color_t fg, char const *fmt, ...)
#if defined(__GNUC__)
    __attribute__((format(printf, 4, 5)))
#endif
    ;
/* Largeur en pixels de la plus longue ligne, à l'échelle 1. */
int plus_text_width(char const *str);
/* Nombre de caractères (et non d'octets) d'une chaîne UTF-8. */
int plus_utf8_length(char const *str);
/* Lit un caractère UTF-8 et avance *s. */
uint32_t plus_utf8_next(char const **s);
/* true si la police a un dessin pour ce caractère. */
bool plus_font_has(uint32_t code);

#ifdef __cplusplus
}
#endif

#endif /* PLUS_GFX_H */
