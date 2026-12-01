// PlusSDK : dessin dans le framebuffer (code portable, commun à tous les HAL).
#include <plus/gfx.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "font.h"
#include "hal.h"

/* Zone de découpage : [cx1, cx2) x [cy1, cy2). */
static int cx1 = 0, cy1 = 0, cx2 = PLUS_W, cy2 = PLUS_H;

plus_color_t *plus_gfx_framebuffer(void)
{
    return hal_framebuffer();
}

void plus_gfx_present(void)
{
    hal_present();
}

static int clampi(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void plus_gfx_clip(int x, int y, int w, int h)
{
    if(w < 0) w = 0;
    if(h < 0) h = 0;
    cx1 = clampi(x, 0, PLUS_W);
    cy1 = clampi(y, 0, PLUS_H);
    cx2 = clampi(x + w, cx1, PLUS_W);
    cy2 = clampi(y + h, cy1, PLUS_H);
}

void plus_gfx_clip_reset(void)
{
    cx1 = 0; cy1 = 0; cx2 = PLUS_W; cy2 = PLUS_H;
}

void plus_gfx_clear(plus_color_t c)
{
    plus_color_t *fb = hal_framebuffer();
    for(int i = 0; i < PLUS_W * PLUS_H; i++) fb[i] = c;
}

void plus_gfx_pixel(int x, int y, plus_color_t c)
{
    if(x < cx1 || x >= cx2 || y < cy1 || y >= cy2) return;
    hal_framebuffer()[y * PLUS_W + x] = c;
}

plus_color_t plus_gfx_get_pixel(int x, int y)
{
    if(x < 0 || x >= PLUS_W || y < 0 || y >= PLUS_H) return 0;
    return hal_framebuffer()[y * PLUS_W + x];
}

void plus_gfx_fill_rect(int x, int y, int w, int h, plus_color_t c)
{
    int x1 = x < cx1 ? cx1 : x;
    int y1 = y < cy1 ? cy1 : y;
    int x2 = x + w > cx2 ? cx2 : x + w;
    int y2 = y + h > cy2 ? cy2 : y + h;
    if(x1 >= x2 || y1 >= y2) return;

    plus_color_t *fb = hal_framebuffer();
    for(int j = y1; j < y2; j++) {
        plus_color_t *row = fb + j * PLUS_W;
        for(int i = x1; i < x2; i++) row[i] = c;
    }
}

void plus_gfx_hline(int x1, int x2, int y, plus_color_t c)
{
    if(x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    plus_gfx_fill_rect(x1, y, x2 - x1 + 1, 1, c);
}

void plus_gfx_vline(int x, int y1, int y2, plus_color_t c)
{
    if(y1 > y2) { int t = y1; y1 = y2; y2 = t; }
    plus_gfx_fill_rect(x, y1, 1, y2 - y1 + 1, c);
}

void plus_gfx_line(int x1, int y1, int x2, int y2, plus_color_t c)
{
    if(y1 == y2) { plus_gfx_hline(x1, x2, y1, c); return; }
    if(x1 == x2) { plus_gfx_vline(x1, y1, y2, c); return; }

    /* Bresenham, toutes directions. */
    int dx = abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
    int dy = -abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;
    while(1) {
        plus_gfx_pixel(x1, y1, c);
        if(x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if(e2 >= dy) { err += dy; x1 += sx; }
        if(e2 <= dx) { err += dx; y1 += sy; }
    }
}

void plus_gfx_rect(int x, int y, int w, int h, plus_color_t c)
{
    if(w <= 0 || h <= 0) return;
    plus_gfx_fill_rect(x, y, w, 1, c);
    plus_gfx_fill_rect(x, y + h - 1, w, 1, c);
    plus_gfx_fill_rect(x, y + 1, 1, h - 2, c);
    plus_gfx_fill_rect(x + w - 1, y + 1, 1, h - 2, c);
}

/* Cercle par l'algorithme du point milieu : les deux variantes partagent
   le même parcours pour que le contour et le disque coïncident. */
static void circle_walk(int cx, int cy, int r, plus_color_t c, bool fill)
{
    if(r < 0) return;
    int x = r, y = 0, err = 1 - r;
    while(x >= y) {
        if(fill) {
            plus_gfx_hline(cx - x, cx + x, cy + y, c);
            plus_gfx_hline(cx - x, cx + x, cy - y, c);
            plus_gfx_hline(cx - y, cx + y, cy + x, c);
            plus_gfx_hline(cx - y, cx + y, cy - x, c);
        }
        else {
            plus_gfx_pixel(cx + x, cy + y, c); plus_gfx_pixel(cx - x, cy + y, c);
            plus_gfx_pixel(cx + x, cy - y, c); plus_gfx_pixel(cx - x, cy - y, c);
            plus_gfx_pixel(cx + y, cy + x, c); plus_gfx_pixel(cx - y, cy + x, c);
            plus_gfx_pixel(cx + y, cy - x, c); plus_gfx_pixel(cx - y, cy - x, c);
        }
        y++;
        if(err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}

void plus_gfx_circle(int cx, int cy, int r, plus_color_t c)
{
    circle_walk(cx, cy, r, c, false);
}

void plus_gfx_fill_circle(int cx, int cy, int r, plus_color_t c)
{
    circle_walk(cx, cy, r, c, true);
}

/* Retrait du bord gauche, à la ligne i (0 = tout en haut) d'un coin de
   rayon r : on garde les pixels dont le centre est dans le cercle. */
static int corner_inset(int r, int i)
{
    int d = 2 * r - 2 * i - 1, x = r;
    while(x > 0 && 4 * x * x + d * d > 4 * r * r) x--;
    return r - x;
}

static int clamp_radius(int r, int w, int h)
{
    if(r > w / 2) r = w / 2;
    if(r > h / 2) r = h / 2;
    return r < 0 ? 0 : r;
}

void plus_gfx_fill_round_rect(int x, int y, int w, int h, int r, plus_color_t c)
{
    if(w <= 0 || h <= 0) return;
    r = clamp_radius(r, w, h);
    for(int j = 0; j < h; j++) {
        int in = 0;
        if(j < r) in = corner_inset(r, j);
        else if(j >= h - r) in = corner_inset(r, h - 1 - j);
        plus_gfx_fill_rect(x + in, y + j, w - 2 * in, 1, c);
    }
}

void plus_gfx_round_rect(int x, int y, int w, int h, int r, plus_color_t c)
{
    if(w <= 0 || h <= 0) return;
    r = clamp_radius(r, w, h);
    /* Côtés droits */
    plus_gfx_fill_rect(x + r, y, w - 2 * r, 1, c);
    plus_gfx_fill_rect(x + r, y + h - 1, w - 2 * r, 1, c);
    plus_gfx_fill_rect(x, y + r, 1, h - 2 * r, c);
    plus_gfx_fill_rect(x + w - 1, y + r, 1, h - 2 * r, c);
    /* Coins : chaque ligne relie le retrait courant à celui de la ligne
       précédente, pour un tracé sans trou. */
    int prev = r;
    for(int i = 0; i < r; i++) {
        int in = corner_inset(r, i);
        int len = (i == 0 ? r - in : prev - in);
        if(len < 1) len = 1;
        plus_gfx_fill_rect(x + in, y + i, len, 1, c);
        plus_gfx_fill_rect(x + w - in - len, y + i, len, 1, c);
        plus_gfx_fill_rect(x + in, y + h - 1 - i, len, 1, c);
        plus_gfx_fill_rect(x + w - in - len, y + h - 1 - i, len, 1, c);
        prev = in;
    }
}

plus_color_t plus_color_mix(plus_color_t a, plus_color_t b, int k)
{
    if(k <= 0) return a;
    if(k >= 256) return b;
    int r = (((a >> 11) & 31) * (256 - k) + ((b >> 11) & 31) * k) >> 8;
    int g = (((a >> 5) & 63) * (256 - k) + ((b >> 5) & 63) * k) >> 8;
    int bl = ((a & 31) * (256 - k) + (b & 31) * k) >> 8;
    return (plus_color_t)((r << 11) | (g << 5) | bl);
}

void plus_gfx_gradient_v(int x, int y, int w, int h, plus_color_t top, plus_color_t bottom)
{
    for(int j = 0; j < h; j++)
        plus_gfx_fill_rect(x, y + j, w, 1,
            plus_color_mix(top, bottom, h > 1 ? j * 256 / (h - 1) : 0));
}

void plus_gfx_subimage(int x, int y, struct plus_image const *img,
    int sx, int sy, int w, int h)
{
    if(!img || !img->pixels) return;
    /* Coupe la source aux bords de l'image. */
    if(sx < 0) { x -= sx; w += sx; sx = 0; }
    if(sy < 0) { y -= sy; h += sy; sy = 0; }
    if(sx + w > img->w) w = img->w - sx;
    if(sy + h > img->h) h = img->h - sy;
    /* Puis la destination à la zone de découpage. */
    if(x < cx1) { sx += cx1 - x; w -= cx1 - x; x = cx1; }
    if(y < cy1) { sy += cy1 - y; h -= cy1 - y; y = cy1; }
    if(x + w > cx2) w = cx2 - x;
    if(y + h > cy2) h = cy2 - y;
    if(w <= 0 || h <= 0) return;

    plus_color_t *fb = hal_framebuffer();
    bool opaque = img->transparent < 0 || img->transparent > 0xffff;
    plus_color_t key = (plus_color_t)img->transparent;

    for(int j = 0; j < h; j++) {
        plus_color_t const *src = img->pixels + (sy + j) * img->w + sx;
        plus_color_t *dst = fb + (y + j) * PLUS_W + x;
        if(opaque) {
            for(int i = 0; i < w; i++) dst[i] = src[i];
        }
        else {
            for(int i = 0; i < w; i++)
                if(src[i] != key) dst[i] = src[i];
        }
    }
}

void plus_gfx_image(int x, int y, struct plus_image const *img)
{
    if(!img) return;
    plus_gfx_subimage(x, y, img, 0, 0, img->w, img->h);
}

/* --- Texte --- */

int plus_utf8_length(char const *str)
{
    int n = 0;
    while(*str) { utf8_next(&str); n++; }
    return n;
}

/* Largeur (échelle 1) de la ligne qui commence en str, jusqu'à '\n' ou '\0'. */
static int line_width(char const *str)
{
    int n = 0;
    while(*str && *str != '\n') { utf8_next(&str); n++; }
    return n ? n * PLUS_FONT_W - 1 : 0;
}

int plus_text_width(char const *str)
{
    int best = 0;
    while(1) {
        int w = line_width(str);
        if(w > best) best = w;
        while(*str && *str != '\n') str++;
        if(!*str) break;
        str++;
    }
    return best;
}

static void draw_glyph(int x, int y, uint32_t code, plus_color_t fg, int s)
{
    uint8_t const *rows = font_glyph(code);
    for(int r = 0; r < 8; r++) {
        uint8_t bits = rows[r];
        if(!bits) continue;
        for(int c = 0; c < 5; c++) {
            if(!(bits & (0x10 >> c))) continue;
            if(s == 1) plus_gfx_pixel(x + c, y + r, fg);
            else plus_gfx_fill_rect(x + c * s, y + r * s, s, s, fg);
        }
    }
}

void plus_text_ex(int x, int y, struct plus_text_style const *style, char const *str)
{
    if(!str || !style) return;
    int s = style->scale ? style->scale : 1;
    if(s > 3) s = 3;

    while(1) {
        int w = line_width(str) * s;
        int lx = x;
        if(style->align == PLUS_ALIGN_CENTER) lx = x - w / 2;
        else if(style->align == PLUS_ALIGN_RIGHT) lx = x - w;

        while(*str && *str != '\n') {
            uint32_t code = utf8_next(&str);
            if(style->bg >= 0 && style->bg <= 0xffff)
                plus_gfx_fill_rect(lx, y, PLUS_FONT_W * s, PLUS_FONT_H * s,
                    (plus_color_t)style->bg);
            draw_glyph(lx, y, code, style->fg, s);
            lx += PLUS_FONT_W * s;
        }
        if(!*str) break;
        str++;
        y += PLUS_FONT_H * s;
    }
}

void plus_text(int x, int y, plus_color_t fg, char const *str)
{
    struct plus_text_style st = { fg, PLUS_NONE, PLUS_ALIGN_LEFT, 1 };
    plus_text_ex(x, y, &st, str);
}

void plus_textf(int x, int y, plus_color_t fg, char const *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    plus_text(x, y, fg, buf);
}

uint32_t plus_utf8_next(char const **s)
{
    return utf8_next(s);
}

bool plus_font_has(uint32_t code)
{
    return font_has_glyph(code);
}
