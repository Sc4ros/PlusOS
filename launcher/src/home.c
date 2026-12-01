// Lanceur PlusOS : écran d'accueil (onglets de catégories, grille 3 x 4).
//
// Flèches : se déplacer. OK/EXE : ouvrir. TAB ◀ ▶ : catégorie.
// SETTINGS : catégorie Réglages. HOME : quitter PlusOS.
// Le code secret (par défaut ↑ ↑ ↓ ↓ ← → ← → OK) ouvre le menu secret.
#include "lc.h"
#include <stdio.h>
#include <string.h>

#define COLS 4
#define ROWS 3
#define PER_PAGE (COLS * ROWS)
#define MAX_APPS 32

#define TAB_Y (PLUS_UI_BAR_H + 2)
#define TAB_H 16
#define GRID_Y (TAB_Y + TAB_H + 4)
#define CELL_W (PLUS_SAFE_W / COLS)
#define CELL_H 53

static int sel[CAT_COUNT];
static plus_key_t history[LC_CODE_MAX];
static int history_len = 0;

static int current_list(lc_app_t const **apps)
{
    return catalog_list(settings.last_cat, apps, MAX_APPS);
}

static void set_cat(int cat)
{
    settings.last_cat = (uint8_t)((cat + CAT_COUNT) % CAT_COUNT);
}

static void remember(plus_key_t k)
{
    if(history_len == LC_CODE_MAX) {
        memmove(history, history + 1, (LC_CODE_MAX - 1) * sizeof *history);
        history_len--;
    }
    history[history_len++] = k;
}

static void home_enter(void)
{
    history_len = 0;
    memset(sel, 0, sizeof sel);
}

static void home_key(plus_event_t const *ev)
{
    /* Le code secret passe avant tout : sa dernière touche (OK) ne doit pas
       ouvrir l'appli sélectionnée. */
    if(ev->type == PLUS_EV_DOWN) {
        remember(ev->key);
        if(code_matches(&secret_code, history, history_len)) {
            history_len = 0;
            lc_open_secret();
            return;
        }
    }

    lc_app_t const *apps[MAX_APPS];
    int n = current_list(apps);
    int *s = &sel[settings.last_cat];
    if(*s >= n) *s = n > 0 ? n - 1 : 0;

    switch(ev->key) {
    case PLUS_KEY_LEFT:  if(*s > 0) (*s)--; break;
    case PLUS_KEY_RIGHT: if(*s < n - 1) (*s)++; break;
    case PLUS_KEY_UP:    if(*s >= COLS) *s -= COLS; break;
    case PLUS_KEY_DOWN:
        if(*s + COLS < n) *s += COLS;
        else if(*s / COLS < (n - 1) / COLS) *s = n - 1;   /* dernière ligne incomplète */
        break;
    case PLUS_KEY_PAGE_UP:   *s = *s >= PER_PAGE ? *s - PER_PAGE : 0; break;
    case PLUS_KEY_PAGE_DOWN:
        if(n > 0) *s = *s + PER_PAGE < n ? *s + PER_PAGE : n - 1;
        break;
    case PLUS_KEY_TAB_PREV: set_cat(settings.last_cat - 1); break;
    case PLUS_KEY_TAB_NEXT: set_cat(settings.last_cat + 1); break;
    case PLUS_KEY_SETTINGS: set_cat(CAT_SETTINGS); break;
    case PLUS_KEY_BACK:     set_cat(CAT_GAMES); break;
    case PLUS_KEY_OK:
    case PLUS_KEY_EXE:
        if(ev->type == PLUS_EV_DOWN && *s < n && apps[*s]->open)
            apps[*s]->open();
        break;
    default:
        break;
    }
}

static void draw_tabs(void)
{
    plus_theme_t const *t = plus_ui_theme();
    int w = PLUS_SAFE_W / CAT_COUNT;
    for(int c = 0; c < CAT_COUNT; c++) {
        int x = PLUS_SAFE_X + c * w;
        bool on = (c == settings.last_cat);
        if(on) plus_gfx_fill_rect(x + 1, TAB_Y, w - 2, TAB_H, t->accent);
        else plus_gfx_rect(x + 1, TAB_Y, w - 2, TAB_H, t->border);
        struct plus_text_style st = {
            on ? t->accent_fg : t->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + w / 2, TAB_Y + 4, &st, cat_name(c));
    }
}

/* Coupe un texte à max_chars caractères (UTF-8) dans buf. */
static char const *fit(char const *s, int max_chars, char *buf, size_t size)
{
    if(plus_utf8_length(s) <= max_chars) return s;
    size_t i = 0;
    int chars = 0;
    while(s[i] && i + 4 < size) {
        if(((unsigned char)s[i] & 0xc0) != 0x80) {
            if(chars == max_chars - 1) break;
            chars++;
        }
        buf[i] = s[i];
        i++;
    }
    buf[i] = '.';
    buf[i + 1] = 0;
    return buf;
}

static void draw_tile(lc_app_t const *a, int x, int y, bool on)
{
    plus_theme_t const *t = plus_ui_theme();
    int w = CELL_W - 6, h = CELL_H - 5;

    plus_gfx_fill_rect(x, y, w, h, on ? t->panel_sel : t->panel);
    plus_gfx_rect(x, y, w, h, on ? t->accent : t->border);
    if(on) plus_gfx_rect(x + 1, y + 1, w - 2, h - 2, t->accent);

    icon_draw(a->icon, x + w / 2, y + 14, on);

    char buf[48];
    char const *value = a->value ? a->value() : NULL;
    struct plus_text_style st = { t->fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    int max = (w - 4) / PLUS_FONT_W;
    plus_text_ex(x + w / 2, y + (value ? 28 : 32),
        &st, fit(PLUS_TR(a->name_fr, a->name_en), max, buf, sizeof buf));
    if(value) {
        st.fg = on ? t->accent : t->muted;
        plus_text_ex(x + w / 2, y + 37, &st, fit(value, max, buf, sizeof buf));
    }
}

static void home_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar("PlusOS");
    draw_tabs();

    lc_app_t const *apps[MAX_APPS];
    int n = current_list(apps);
    int s = sel[settings.last_cat];
    if(s >= n) s = n > 0 ? n - 1 : 0;

    if(n == 0) {
        char const *msg = settings.last_cat == CAT_COURSES
            ? PLUS_TR("Les fiches de cours arrivent bientôt.",
                      "Course sheets are coming soon.")
            : PLUS_TR("Rien ici pour l'instant.", "Nothing here yet.");
        struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(PLUS_W / 2, GRID_Y + 70, &st, msg);
    }

    int page = s / PER_PAGE;
    for(int i = page * PER_PAGE; i < n && i < (page + 1) * PER_PAGE; i++) {
        int k = i - page * PER_PAGE;
        int x = PLUS_SAFE_X + (k % COLS) * CELL_W + 3;
        int y = GRID_Y + (k / COLS) * CELL_H;
        draw_tile(apps[i], x, y, i == s);
    }

    char hint[96];
    int pages = (n + PER_PAGE - 1) / PER_PAGE;
    if(pages > 1)
        snprintf(hint, sizeof hint, "%s  %d/%d",
            PLUS_TR("OK ouvrir  TAB catégorie  HOME quitter",
                    "OK open  TAB category  HOME quit"), page + 1, pages);
    else
        snprintf(hint, sizeof hint, "%s",
            PLUS_TR("OK ouvrir  TAB catégorie  HOME quitter",
                    "OK open  TAB category  HOME quit"));
    plus_ui_hint(hint);
}

lc_screen_t const screen_home = {
    .enter = home_enter,
    .key = home_key,
    .draw = home_draw,
};
