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
#define MAX_APPS 64

#define TAB_Y (PLUS_UI_BAR_H + 2)
#define TAB_H 15
#define GRID_Y (TAB_Y + TAB_H + 5)
#define CELL_W (PLUS_SAFE_W / COLS)
#define CELL_H 52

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

/* --- Sélection animée : le cadre glisse d'une tuile à l'autre --- */

#define SLIDE_MS 110

static struct {
    int fx, fy, tx, ty;      /* départ et arrivée (pixels) */
    uint32_t start;
    bool on;
} slide;

static void tile_pos(int index, int *x, int *y)
{
    int k = index % PER_PAGE;
    *x = PLUS_SAFE_X + (k % COLS) * CELL_W + 3;
    *y = GRID_Y + (k / COLS) * CELL_H;
}

/* Position affichée du cadre à l'instant now. */
static void slide_pos(uint32_t now, int *x, int *y)
{
    if(!slide.on) { *x = slide.tx; *y = slide.ty; return; }
    uint32_t t = now - slide.start;
    if(t >= SLIDE_MS) t = SLIDE_MS;
    int p = (int)(t * 256 / SLIDE_MS), q = 256 - p;
    int e = 256 - q * q / 256;            /* ralentit à l'arrivée */
    *x = slide.fx + (slide.tx - slide.fx) * e / 256;
    *y = slide.fy + (slide.ty - slide.fy) * e / 256;
}

static void slide_to(int index, bool animate)
{
    int x, y;
    tile_pos(index, &x, &y);
    if(animate && (x != slide.tx || y != slide.ty)) {
        uint32_t now = plus_time_ms();
        slide_pos(now, &slide.fx, &slide.fy);
        slide.start = now;
        slide.on = true;
    }
    else {
        slide.on = false;
    }
    slide.tx = x;
    slide.ty = y;
}

void lc_settle(void)
{
    slide.on = false;
    lc_course_settle();
    nav_settle();
}

static bool home_tick(uint32_t now)
{
    if(!slide.on) return false;
    if(now - slide.start >= SLIDE_MS) slide.on = false;
    return true;
}

static void home_enter(void)
{
    history_len = 0;
    memset(sel, 0, sizeof sel);
    slide_to(0, false);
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
    int old_cat = settings.last_cat, old_sel = *s;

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
        return;
    default:
        return;
    }

    /* Le cadre glisse dans la même page ; il saute sinon. */
    int cur = sel[settings.last_cat];
    bool same_page = settings.last_cat == old_cat && cur / PER_PAGE == old_sel / PER_PAGE;
    slide_to(cur, same_page);
}

/* --- Dessin --- */

static void draw_tabs(void)
{
    plus_theme_t const *t = plus_ui_theme();
    int w = PLUS_SAFE_W / CAT_COUNT;
    for(int c = 0; c < CAT_COUNT; c++) {
        int x = PLUS_SAFE_X + c * w;
        bool on = (c == settings.last_cat);
        if(on) {
            plus_gfx_fill_round_rect(x + 3, TAB_Y + 1, w - 6, TAB_H, 7,
                plus_color_mix(t->accent, PLUS_BLACK, 70));
            plus_gfx_fill_round_rect(x + 3, TAB_Y, w - 6, TAB_H, 7, t->accent);
        }
        else {
            plus_gfx_fill_round_rect(x + 3, TAB_Y, w - 6, TAB_H, 7,
                plus_color_mix(t->bg, t->panel, 160));
        }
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

#define TILE_W (CELL_W - 6)
#define TILE_H (CELL_H - 5)

/* Sous-titre d'une tuile : réglage courant, ou record d'un jeu. */
static char const *tile_value(lc_app_t const *a, char *buf, size_t size)
{
    if(a->value) return a->value();
    if(a->game) {
        int32_t best = lc_game_best(a->game);
        if(best <= 0) return NULL;
        snprintf(buf, size, "%s %ld", plus_tr(PLUS_STR_BEST), (long)best);
        return buf;
    }
    return NULL;
}

static void draw_tile_back(int x, int y)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_gfx_fill_round_rect(x + 1, y + 2, TILE_W, TILE_H, 7, plus_color_mix(t->bg, PLUS_BLACK, 40));
    plus_gfx_fill_round_rect(x, y, TILE_W, TILE_H, 7, t->panel);
}

static void draw_tile_content(lc_app_t const *a, int x, int y, bool on)
{
    plus_theme_t const *t = plus_ui_theme();
    icon_draw(a->icon, x + TILE_W / 2, y + 15, on);

    char buf[48], vbuf[32];
    char const *value = tile_value(a, vbuf, sizeof vbuf);
    struct plus_text_style st = { t->fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    int max = (TILE_W - 4) / PLUS_FONT_W;
    plus_text_ex(x + TILE_W / 2, y + (value ? 28 : 32),
        &st, fit(PLUS_TR(a->name_fr, a->name_en), max, buf, sizeof buf));
    if(value) {
        st.fg = on ? t->accent : t->muted;
        plus_text_ex(x + TILE_W / 2, y + 37, &st, fit(value, max, buf, sizeof buf));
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

    int page = s / PER_PAGE, first = page * PER_PAGE;
    int last = n < first + PER_PAGE ? n : first + PER_PAGE;
    for(int i = first; i < last; i++) {
        int x, y;
        tile_pos(i, &x, &y);
        draw_tile_back(x, y);
    }
    if(n > 0) {
        /* Cadre de sélection (éventuellement en train de glisser). */
        int hx, hy;
        /* Hors animation, le cadre suit toujours la sélection réelle. */
        if(!slide.on) tile_pos(s, &slide.tx, &slide.ty);
        slide_pos(plus_time_ms(), &hx, &hy);
        plus_gfx_fill_round_rect(hx, hy, TILE_W, TILE_H, 7, t->panel_sel);
        plus_gfx_round_rect(hx, hy, TILE_W, TILE_H, 7, t->accent);
        plus_gfx_round_rect(hx + 1, hy + 1, TILE_W - 2, TILE_H - 2, 6, t->accent);
    }
    for(int i = first; i < last; i++) {
        int x, y;
        tile_pos(i, &x, &y);
        draw_tile_content(apps[i], x, y, i == s);
    }

    /* Points de pagination */
    int pages = (n + PER_PAGE - 1) / PER_PAGE;
    if(pages > 1)
        for(int p = 0; p < pages; p++) {
            int x = PLUS_W / 2 - (pages - 1) * 5 + p * 10;
            plus_gfx_fill_circle(x, GRID_Y + ROWS * CELL_H + 4, p == page ? 3 : 2,
                p == page ? t->accent : t->border);
        }

    /* Ligne du bas : appli choisie à gauche, touches à droite. */
    plus_ui_hint(NULL);
    int y = PLUS_UI_BOTTOM + 2;
    if(n > 0) {
        char line[64], vbuf[32];
        char const *value = tile_value(apps[s], vbuf, sizeof vbuf);
        if(value) snprintf(line, sizeof line, "%s  -  %s", PLUS_TR(apps[s]->name_fr, apps[s]->name_en), value);
        else snprintf(line, sizeof line, "%s", PLUS_TR(apps[s]->name_fr, apps[s]->name_en));
        plus_text(PLUS_SAFE_X + 4, y, t->fg, line);
    }
    struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
    plus_text_ex(PLUS_SAFE_X + PLUS_SAFE_W - 4, y, &st,
        PLUS_TR("OK ouvrir  TAB catégorie", "OK open  TAB category"));
}

lc_screen_t const screen_home = {
    .enter = home_enter,
    .key = home_key,
    .draw = home_draw,
    .tick = home_tick,
};
