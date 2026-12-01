// Tests du dessin et de la police.
#include <plus/plus.h>
#include <string.h>
#include "font.h"
#include "test.h"

static int count_color(plus_color_t c)
{
    plus_color_t const *fb = plus_gfx_framebuffer();
    int n = 0;
    for(int i = 0; i < PLUS_W * PLUS_H; i++) n += (fb[i] == c);
    return n;
}

static void test_rgb(void)
{
    CHECK_EQ(PLUS_RGB(255, 255, 255), 0xffff);
    CHECK_EQ(PLUS_RGB(255, 0, 0), 0xf800);
    CHECK_EQ(PLUS_RGB(0, 255, 0), 0x07e0);
    CHECK_EQ(PLUS_RGB(0, 0, 255), 0x001f);
    CHECK_EQ(PLUS_RGB(0, 0, 0), 0);
}

static void test_clear_pixel(void)
{
    plus_gfx_clear(PLUS_BLUE);
    CHECK_EQ(count_color(PLUS_BLUE), PLUS_W * PLUS_H);
    plus_gfx_pixel(0, 0, PLUS_RED);
    plus_gfx_pixel(PLUS_W - 1, PLUS_H - 1, PLUS_RED);
    plus_gfx_pixel(-1, 5, PLUS_RED);          /* hors écran : ignoré */
    plus_gfx_pixel(5, PLUS_H, PLUS_RED);
    CHECK_EQ(count_color(PLUS_RED), 2);
    CHECK_EQ(plus_gfx_get_pixel(PLUS_W - 1, PLUS_H - 1), PLUS_RED);
    CHECK_EQ(plus_gfx_get_pixel(PLUS_W, 0), 0);
}

static void test_fill_rect_clipping(void)
{
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_fill_rect(-5, -5, 10, 10, PLUS_WHITE);       /* 5 x 5 visibles */
    CHECK_EQ(count_color(PLUS_WHITE), 25);
    plus_gfx_fill_rect(PLUS_W - 3, PLUS_H - 2, 10, 10, PLUS_RED);
    CHECK_EQ(count_color(PLUS_RED), 6);
    plus_gfx_fill_rect(10, 10, 0, 5, PLUS_GREEN);
    plus_gfx_fill_rect(10, 10, -3, 5, PLUS_GREEN);
    CHECK_EQ(count_color(PLUS_GREEN), 0);

    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_clip(100, 100, 20, 10);
    plus_gfx_fill_rect(0, 0, PLUS_W, PLUS_H, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 200);
    CHECK_EQ(plus_gfx_get_pixel(99, 100), PLUS_BLACK);
    CHECK_EQ(plus_gfx_get_pixel(119, 109), PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(120, 109), PLUS_BLACK);
    plus_gfx_clip_reset();
    plus_gfx_fill_rect(0, 0, PLUS_W, PLUS_H, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), PLUS_W * PLUS_H);

    /* Découpage plus grand que l'écran : ramené à l'écran. */
    plus_gfx_clip(-50, -50, 10000, 10000);
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_fill_rect(-10, -10, PLUS_W + 20, PLUS_H + 20, PLUS_RED);
    CHECK_EQ(count_color(PLUS_RED), PLUS_W * PLUS_H);
}

static void test_rect_outline(void)
{
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_rect(10, 10, 5, 4, PLUS_WHITE);
    /* Périmètre d'un 5 x 4 : 2 * 5 + 2 * 2 = 14 pixels. */
    CHECK_EQ(count_color(PLUS_WHITE), 14);
    CHECK_EQ(plus_gfx_get_pixel(12, 11), PLUS_BLACK);
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_rect(0, 0, 1, 1, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 1);
}

static void test_lines(void)
{
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_hline(20, 10, 5, PLUS_WHITE);   /* bornes inversées */
    CHECK_EQ(count_color(PLUS_WHITE), 11);
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_vline(5, 0, 9, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 10);

    /* Diagonale : un pixel par colonne, extrémités incluses. */
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_line(0, 0, 9, 9, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 10);
    CHECK_EQ(plus_gfx_get_pixel(9, 9), PLUS_WHITE);

    /* Même tracé dans les deux sens pour une pente simple. */
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_line(3, 7, 40, 19, PLUS_WHITE);
    int a = count_color(PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(3, 7), PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(40, 19), PLUS_WHITE);
    CHECK_EQ(a, 38);   /* une colonne par pixel : 40 - 3 + 1 */

    /* Ligne qui sort de l'écran : pas de plantage, pixels visibles seulement. */
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_line(-100, -100, PLUS_W + 100, PLUS_H + 100, PLUS_WHITE);
    CHECK(count_color(PLUS_WHITE) > 100);
}

static void test_circles(void)
{
    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_fill_circle(50, 50, 10, PLUS_WHITE);
    int area = count_color(PLUS_WHITE);
    /* Aire théorique pi * r^2 = 314 : on reste proche. */
    CHECK(area > 290 && area < 380);
    /* Symétrie. */
    for(int d = 0; d <= 10; d++) {
        CHECK_EQ(plus_gfx_get_pixel(50 + d, 50), plus_gfx_get_pixel(50 - d, 50));
        CHECK_EQ(plus_gfx_get_pixel(50, 50 + d), plus_gfx_get_pixel(50, 50 - d));
    }
    CHECK_EQ(plus_gfx_get_pixel(60, 50), PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(61, 50), PLUS_BLACK);

    /* Le contour est inclus dans le disque. */
    plus_gfx_circle(50, 50, 10, PLUS_RED);
    CHECK_EQ(count_color(PLUS_RED) + count_color(PLUS_WHITE), area);

    plus_gfx_clear(PLUS_BLACK);
    plus_gfx_fill_circle(0, 0, 0, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 1);
    plus_gfx_circle(10, 10, -1, PLUS_WHITE);
    CHECK_EQ(count_color(PLUS_WHITE), 1);
}

static void test_images(void)
{
    plus_color_t const px[6] = { 1, 2, 3, 4, 5, 6 };   /* 3 x 2 */
    struct plus_image img = { 3, 2, PLUS_NONE, px };
    plus_gfx_clear(0);
    plus_gfx_image(10, 20, &img);
    CHECK_EQ(plus_gfx_get_pixel(10, 20), 1);
    CHECK_EQ(plus_gfx_get_pixel(12, 21), 6);
    CHECK_EQ(plus_gfx_get_pixel(13, 21), 0);

    /* Couleur transparente : 3 n'est pas dessiné. */
    struct plus_image tr = { 3, 2, 3, px };
    plus_gfx_clear(0xaaaa);
    plus_gfx_image(0, 0, &tr);
    CHECK_EQ(plus_gfx_get_pixel(2, 0), 0xaaaa);
    CHECK_EQ(plus_gfx_get_pixel(1, 0), 2);

    /* Bord gauche hors écran. */
    plus_gfx_clear(0);
    plus_gfx_image(-2, 0, &img);
    CHECK_EQ(plus_gfx_get_pixel(0, 0), 3);
    CHECK_EQ(plus_gfx_get_pixel(0, 1), 6);
    CHECK_EQ(plus_gfx_get_pixel(1, 0), 0);

    /* Sous-image : la colonne du milieu seulement. */
    plus_gfx_clear(0);
    plus_gfx_subimage(5, 5, &img, 1, 0, 1, 2);
    CHECK_EQ(plus_gfx_get_pixel(5, 5), 2);
    CHECK_EQ(plus_gfx_get_pixel(5, 6), 5);
    CHECK_EQ(plus_gfx_get_pixel(6, 5), 0);

    /* Sous-image plus grande que la source : coupée. */
    plus_gfx_clear(0);
    plus_gfx_subimage(0, 0, &img, 2, 1, 50, 50);
    CHECK_EQ(plus_gfx_get_pixel(0, 0), 6);
    CHECK_EQ(plus_gfx_get_pixel(1, 0), 0);
    plus_gfx_image(0, 0, NULL);   /* ne plante pas */
}

static void test_utf8(void)
{
    char const *s = "aé€\xff" "b";
    CHECK_EQ(utf8_next(&s), 'a');
    CHECK_EQ(utf8_next(&s), 0xe9);
    CHECK_EQ(utf8_next(&s), 0x20ac);
    CHECK_EQ(utf8_next(&s), '?');   /* octet invalide */
    CHECK_EQ(utf8_next(&s), 'b');
    CHECK_EQ(*s, 0);

    char const *cut = "\xc3";       /* séquence coupée par la fin */
    CHECK_EQ(utf8_next(&cut), '?');
    CHECK_EQ(*cut, 0);

    CHECK_EQ(plus_utf8_length("été"), 3);
    CHECK_EQ(plus_utf8_length(""), 0);
}

static void test_font_coverage(void)
{
    for(uint32_t c = 0x20; c <= 0x7e; c++) CHECK(font_has_glyph(c));
    char const *accents = "àâçéèêëîïôùûÀÇÉÈ«»°²×÷πθ←↑→↓√";
    while(*accents) {
        uint32_t c = utf8_next(&accents);
        CHECK(font_has_glyph(c));
    }
    CHECK(!font_has_glyph(0x20ac));   /* € : absent, affiché comme '?' */
    CHECK(font_glyph(0x20ac) == font_glyph('?'));
    /* Glyphes distincts pour des lettres proches. */
    CHECK(memcmp(font_glyph(0xe9), font_glyph('e'), 8) != 0);
    CHECK(memcmp(font_glyph('0'), font_glyph('O'), 8) != 0);
}

static void test_text_metrics(void)
{
    CHECK_EQ(plus_text_width(""), 0);
    CHECK_EQ(plus_text_width("A"), 5);
    CHECK_EQ(plus_text_width("AB"), 11);
    CHECK_EQ(plus_text_width("été"), 17);           /* 3 caractères */
    CHECK_EQ(plus_text_width("ab\nabcd\nx"), 23);   /* la plus longue ligne */
}

static void test_text_draw(void)
{
    plus_gfx_clear(PLUS_BLACK);
    plus_text(0, 0, PLUS_WHITE, "I");
    /* I : 3 + 1 * 5 + 3 = 11 pixels allumés. */
    CHECK_EQ(count_color(PLUS_WHITE), 11);
    CHECK_EQ(plus_gfx_get_pixel(1, 0), PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(0, 0), PLUS_BLACK);

    /* Échelle 2 : 4 fois plus de pixels. */
    plus_gfx_clear(PLUS_BLACK);
    struct plus_text_style st = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_LEFT, 2 };
    plus_text_ex(0, 0, &st, "I");
    CHECK_EQ(count_color(PLUS_WHITE), 44);

    /* Fond : une case de 6 x 9 par caractère. */
    plus_gfx_clear(PLUS_BLACK);
    struct plus_text_style bg = { PLUS_WHITE, PLUS_RED, PLUS_ALIGN_LEFT, 1 };
    plus_text_ex(0, 0, &bg, "  ");
    CHECK_EQ(count_color(PLUS_RED), 2 * PLUS_FONT_W * PLUS_FONT_H);

    /* Alignement à droite : le texte finit en x - 1. */
    plus_gfx_clear(PLUS_BLACK);
    struct plus_text_style r = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
    plus_text_ex(100, 0, &r, "L");
    CHECK_EQ(plus_gfx_get_pixel(99, 6), PLUS_WHITE);   /* barre du bas de L */
    CHECK_EQ(plus_gfx_get_pixel(95, 0), PLUS_WHITE);
    CHECK_EQ(plus_gfx_get_pixel(100, 6), PLUS_BLACK);

    /* Retour à la ligne. */
    plus_gfx_clear(PLUS_BLACK);
    plus_text(0, 0, PLUS_WHITE, "I\nI");
    CHECK_EQ(count_color(PLUS_WHITE), 22);
    CHECK_EQ(plus_gfx_get_pixel(1, PLUS_FONT_H), PLUS_WHITE);

    /* printf */
    plus_gfx_clear(PLUS_BLACK);
    plus_textf(0, 0, PLUS_WHITE, "%d", 11);
    plus_color_t const *fb = plus_gfx_framebuffer();
    plus_color_t ref[PLUS_W * 8];
    memcpy(ref, fb, sizeof ref);
    plus_gfx_clear(PLUS_BLACK);
    plus_text(0, 0, PLUS_WHITE, "11");
    CHECK(memcmp(ref, fb, sizeof ref) == 0);
}

static void test_present(void)
{
    plus_gfx_clear(PLUS_GREEN);
    plus_gfx_present();
    /* Le contenu est conservé après present (même règle que sur gint). */
    CHECK_EQ(count_color(PLUS_GREEN), PLUS_W * PLUS_H);
}

struct test_case const gfx_tests[] = {
    { "rgb", test_rgb },
    { "clear_pixel", test_clear_pixel },
    { "fill_rect_clipping", test_fill_rect_clipping },
    { "rect_outline", test_rect_outline },
    { "lines", test_lines },
    { "circles", test_circles },
    { "images", test_images },
    { "utf8", test_utf8 },
    { "font_coverage", test_font_coverage },
    { "text_metrics", test_text_metrics },
    { "text_draw", test_text_draw },
    { "present", test_present },
    { NULL, NULL },
};
