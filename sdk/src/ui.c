// PlusSDK : éléments d'interface communs.
#include <plus/plus.h>
#include <string.h>

static plus_theme_t const default_theme = {
    .bg = PLUS_RGB(244, 246, 250),
    .fg = PLUS_RGB(24, 28, 40),
    .muted = PLUS_RGB(110, 118, 136),
    .accent = PLUS_RGB(40, 116, 232),
    .accent_fg = PLUS_WHITE,
    .bar_bg = PLUS_RGB(28, 40, 72),
    .bar_fg = PLUS_WHITE,
    .panel = PLUS_WHITE,
    .panel_sel = PLUS_RGB(220, 232, 252),
    .border = PLUS_RGB(200, 206, 218),
    .danger = PLUS_RGB(208, 48, 48),
};

static plus_theme_t const *theme = &default_theme;

void plus_ui_set_theme(plus_theme_t const *t)
{
    theme = t ? t : &default_theme;
}

plus_theme_t const *plus_ui_theme(void)
{
    return theme;
}

void plus_ui_clear(void)
{
    plus_gfx_clear(theme->bg);
}

void plus_ui_bar(char const *title, char const *right)
{
    /* Léger dégradé, et un filet de la couleur principale en bas. */
    plus_gfx_gradient_v(0, 0, PLUS_W, PLUS_UI_BAR_H - 1,
        plus_color_mix(theme->bar_bg, PLUS_WHITE, 28), theme->bar_bg);
    plus_gfx_fill_rect(0, PLUS_UI_BAR_H - 1, PLUS_W, 1,
        plus_color_mix(theme->bar_bg, theme->accent, 150));
    int y = (PLUS_UI_BAR_H - PLUS_FONT_H) / 2 + 1;
    if(title) plus_text(PLUS_SAFE_X + 4, y, theme->bar_fg, title);
    if(right) {
        struct plus_text_style st = { theme->bar_fg, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
        plus_text_ex(PLUS_SAFE_X + PLUS_SAFE_W - 4, y, &st, right);
    }
}

void plus_ui_hint(char const *text)
{
    int y = PLUS_UI_BOTTOM;
    plus_gfx_hline(PLUS_SAFE_X, PLUS_SAFE_X + PLUS_SAFE_W - 1, y, theme->border);
    if(text) plus_text(PLUS_SAFE_X + 4, y + 2, theme->muted, text);
}

/* Copie au plus n octets dans un tampon terminé par \0. */
static void copy_part(char *dst, size_t size, char const *src, size_t n)
{
    if(n >= size) n = size - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

int plus_ui_text_wrap(int x, int y, int w, plus_color_t fg, char const *text)
{
    char line[160];
    int y0 = y;
    char const *p = text;

    while(p && *p) {
        /* Cherche la plus longue suite de mots qui tient dans w. */
        char const *end = p, *best = NULL;
        while(1) {
            char const *q = end;
            while(*q && *q != ' ' && *q != '\n') q++;
            copy_part(line, sizeof line, p, (size_t)(q - p));
            if(plus_text_width(line) > w && best) break;
            best = q;
            if(*q != ' ') break;
            end = q + 1;
        }
        copy_part(line, sizeof line, p, (size_t)(best - p));
        plus_text(x, y, fg, line);
        y += PLUS_FONT_H + 2;
        p = best;
        if(*p == ' ' || *p == '\n') p++;
    }
    return y - y0;
}

void plus_ui_dialog(char const *title, char const *text, char const *hint)
{
    plus_ui_dim();
    int w = 300, x = (PLUS_W - w) / 2;
    int inner = w - 20;

    /* Hauteur du texte : on le mesure en le dessinant hors de l'écran. */
    plus_gfx_clip(0, 0, 0, 0);
    int text_h = text ? plus_ui_text_wrap(0, 0, inner, theme->fg, text) : 0;
    plus_gfx_clip_reset();

    int h = 24 + text_h + (hint ? 18 : 6);
    int y = (PLUS_H - h) / 2;

    /* Ombre douce, bandeau de titre et corps arrondis. */
    plus_color_t shadow = plus_color_mix(theme->bg, PLUS_BLACK, 70);
    plus_gfx_fill_round_rect(x + 2, y + 3, w, h, 7, shadow);
    plus_gfx_fill_round_rect(x, y, w, h, 7, theme->accent);
    plus_gfx_fill_round_rect(x + 1, y + 16, w - 2, h - 17, 6, theme->panel);
    plus_gfx_fill_rect(x + 1, y + 16, w - 2, 6, theme->panel);
    if(title) {
        struct plus_text_style st = { theme->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + w / 2, y + 4, &st, title);
    }
    if(text) plus_ui_text_wrap(x + 10, y + 22, inner, theme->fg, text);
    if(hint) {
        struct plus_text_style st = { theme->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + w / 2, y + h - 13, &st, hint);
    }
}

/* --- Liste --- */

static void list_fix(plus_ui_list_t *l)
{
    if(l->count <= 0) { l->sel = l->top = 0; return; }
    if(l->sel < 0) l->sel = 0;
    if(l->sel >= l->count) l->sel = l->count - 1;
    if(l->visible < 1) l->visible = 1;
    if(l->sel < l->top) l->top = l->sel;
    if(l->sel >= l->top + l->visible) l->top = l->sel - l->visible + 1;
    int max_top = l->count - l->visible;
    if(max_top < 0) max_top = 0;
    if(l->top > max_top) l->top = max_top;
    if(l->top < 0) l->top = 0;
}

void plus_ui_list_init(plus_ui_list_t *list, int count, int visible)
{
    list->count = count;
    list->visible = visible;
    list->sel = 0;
    list->top = 0;
    list_fix(list);
}

plus_ui_action_t plus_ui_list_key(plus_ui_list_t *l, plus_key_t key)
{
    switch(key) {
    case PLUS_KEY_BACK: return PLUS_UI_BACK;
    case PLUS_KEY_OK: case PLUS_KEY_EXE:
        return l->count > 0 ? PLUS_UI_CHOSEN : PLUS_UI_NONE;
    case PLUS_KEY_LEFT: return l->count > 0 ? PLUS_UI_LEFT : PLUS_UI_NONE;
    case PLUS_KEY_RIGHT: return l->count > 0 ? PLUS_UI_RIGHT : PLUS_UI_NONE;
    case PLUS_KEY_UP:
        if(l->count <= 1) return PLUS_UI_NONE;
        l->sel = l->sel > 0 ? l->sel - 1 : l->count - 1;
        break;
    case PLUS_KEY_DOWN:
        if(l->count <= 1) return PLUS_UI_NONE;
        l->sel = l->sel < l->count - 1 ? l->sel + 1 : 0;
        break;
    case PLUS_KEY_PAGE_UP:
        l->sel -= l->visible;
        break;
    case PLUS_KEY_PAGE_DOWN:
        l->sel += l->visible;
        break;
    default:
        return PLUS_UI_NONE;
    }
    list_fix(l);
    return PLUS_UI_MOVED;
}

void plus_ui_list_draw(plus_ui_list_t const *l, int x, int y, int w,
    plus_ui_item_fn item, void *ctx)
{
    bool scroll = l->count > l->visible;
    int row_w = scroll ? w - 6 : w;

    for(int r = 0; r < l->visible; r++) {
        int i = l->top + r;
        if(i >= l->count) break;
        int ry = y + r * PLUS_UI_ROW_H;
        bool sel = (i == l->sel);

        if(sel) {
            plus_gfx_fill_round_rect(x, ry, row_w, PLUS_UI_ROW_H - 1, 5, theme->panel_sel);
            plus_gfx_fill_round_rect(x + 2, ry + 3, 3, PLUS_UI_ROW_H - 7, 1, theme->accent);
        }
        char const *label = NULL, *value = NULL;
        item(i, &label, &value, ctx);
        int ty = ry + (PLUS_UI_ROW_H - 1 - PLUS_FONT_H) / 2 + 1;
        if(label) plus_text(x + 8, ty, theme->fg, label);
        if(value) {
            struct plus_text_style st = {
                sel ? theme->accent : theme->muted, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
            plus_text_ex(x + row_w - 6, ty, &st, value);
        }
    }

    if(scroll) {
        int track_h = l->visible * PLUS_UI_ROW_H - 1;
        int thumb_h = track_h * l->visible / l->count;
        if(thumb_h < 6) thumb_h = 6;
        int thumb_y = (track_h - thumb_h) * l->top / (l->count - l->visible);
        plus_gfx_fill_rect(x + w - 3, y, 3, track_h, theme->border);
        plus_gfx_fill_rect(x + w - 3, y + thumb_y, 3, thumb_h, theme->accent);
    }
}

void plus_ui_dim(void)
{
    /* Retire un quart de chaque composante (décalage par composante : aucun
       débordement d'une couleur sur l'autre). */
    plus_color_t *fb = plus_gfx_framebuffer();
    for(int i = 0; i < PLUS_W * PLUS_H; i++) {
        plus_color_t c = fb[i];
        fb[i] = (plus_color_t)(c - ((c >> 2) & 0x39e7));
    }
}
