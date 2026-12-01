// Lanceur PlusOS : liste des applis par catégorie et icônes (dessins
// originaux faits avec les primitives du SDK).
#include "lc.h"

/* --- Actions des tuiles de la catégorie Réglages --- */

static void toggle_lang(void)
{
    settings.lang = settings.lang == PLUS_LANG_FR ? PLUS_LANG_EN : PLUS_LANG_FR;
    settings_apply();
    settings_save();
}

static char const *value_lang(void)
{
    return settings.lang == PLUS_LANG_FR ? "Français" : "English";
}

static void next_theme(void)
{
    settings.theme = (uint8_t)theme_cycle(settings.theme, +1);
    settings_apply();
    settings_save();
}

static char const *value_theme(void)
{
    lc_theme_t const *t = theme_get(settings.theme);
    return PLUS_TR(t->name_fr, t->name_en);
}

static void toggle_anim(void)
{
    settings.boot_anim = !settings.boot_anim;
    settings_save();
}

static char const *value_anim(void)
{
    return settings.boot_anim ? plus_tr(PLUS_STR_YES) : plus_tr(PLUS_STR_NO);
}

static void open_demo(void)    { nav_push(&screen_demo); }
static void open_stars(void)   { nav_push(&screen_stars); }
static void open_about(void)   { nav_push(&screen_about); }
static void open_code(void)    { nav_push(&screen_code); }
static void open_saves(void)   { nav_push(&screen_saves); }

static lc_app_t const apps[] = {
    { "Démo SDK", "SDK demo", CAT_GAMES, ICON_DEMO, 0, open_demo, NULL },
    { "Étoiles", "Stars", CAT_GAMES, ICON_STARS, LC_UNLOCK_BONUS, open_stars, NULL },
    { "À propos", "About", CAT_TOOLS, ICON_INFO, 0, open_about, NULL },
    { "Langue", "Language", CAT_SETTINGS, ICON_LANG, 0, toggle_lang, value_lang },
    { "Thème", "Theme", CAT_SETTINGS, ICON_THEME, 0, next_theme, value_theme },
    { "Animation", "Animation", CAT_SETTINGS, ICON_ANIM, 0, toggle_anim, value_anim },
    { "Code", "Code", CAT_SETTINGS, ICON_CODE, 0, open_code, NULL },
    { "Sauvegardes", "Saves", CAT_SETTINGS, ICON_SAVE, 0, open_saves, NULL },
};

char const *cat_name(int cat)
{
    switch(cat) {
    case CAT_GAMES: return PLUS_TR("Jeux", "Games");
    case CAT_COURSES: return PLUS_TR("Cours", "Courses");
    case CAT_TOOLS: return PLUS_TR("Outils", "Tools");
    case CAT_SETTINGS: return plus_tr(PLUS_STR_SETTINGS);
    default: return "?";
    }
}

int catalog_list(int cat, lc_app_t const **out, int max)
{
    int n = 0;
    for(size_t i = 0; i < sizeof apps / sizeof *apps; i++) {
        lc_app_t const *a = &apps[i];
        if(a->cat != cat) continue;
        if(a->unlock && !(settings.unlocked & a->unlock)) continue;
        if(n < max) out[n] = a;
        n++;
    }
    return n < max ? n : max;
}

/* --- Icônes : 32 x 24 pixels centrés sur (cx, cy) --- */

static void triangle_right(int x, int y, int h, plus_color_t c)
{
    /* Triangle plein pointant vers la droite, de hauteur h. */
    for(int i = 0; i < h; i++) {
        int d = i < h / 2 ? i : h - 1 - i;
        plus_gfx_hline(x, x + d, y + i, c);
    }
}

void icon_draw(int icon, int cx, int cy, bool selected)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_color_t a = t->accent, fg = t->fg;
    plus_color_t white = PLUS_WHITE;
    int x = cx - 16, y = cy - 12;
    (void)selected;

    switch(icon) {
    case ICON_DEMO: {
        static plus_color_t const c[4] = {
            PLUS_RGB(230, 60, 60), PLUS_RGB(240, 200, 40),
            PLUS_RGB(60, 180, 80), PLUS_RGB(40, 116, 232) };
        for(int i = 0; i < 4; i++)
            plus_gfx_fill_rect(x + 4 + (i % 2) * 13, y + 1 + (i / 2) * 12, 11, 10, c[i]);
        break;
    }
    case ICON_STARS: {
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(16, 18, 40));
        static int const pts[][2] = { {4,4}, {26,3}, {9,18}, {28,20}, {20,9}, {3,13} };
        for(size_t i = 0; i < sizeof pts / sizeof *pts; i++)
            plus_gfx_pixel(x + pts[i][0], y + pts[i][1], white);
        plus_gfx_hline(x + 11, x + 19, y + 12, PLUS_RGB(255, 220, 80));
        plus_gfx_vline(x + 15, y + 8, y + 16, PLUS_RGB(255, 220, 80));
        plus_gfx_fill_rect(x + 14, y + 11, 3, 3, PLUS_RGB(255, 220, 80));
        break;
    }
    case ICON_INFO:
        plus_gfx_fill_circle(cx, cy, 11, a);
        plus_gfx_fill_rect(cx - 1, cy - 7, 3, 3, t->accent_fg);
        plus_gfx_fill_rect(cx - 1, cy - 2, 3, 9, t->accent_fg);
        break;
    case ICON_LANG: {
        plus_gfx_fill_rect(x + 2, y + 2, 28, 16, a);
        triangle_right(x + 8, y + 18, 6, a);
        struct plus_text_style st = { t->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(cx, y + 6, &st, settings.lang == PLUS_LANG_FR ? "FR" : "EN");
        break;
    }
    case ICON_THEME:
        plus_gfx_fill_circle(cx, cy, 11, t->panel_sel);
        plus_gfx_circle(cx, cy, 11, fg);
        plus_gfx_fill_circle(cx - 5, cy - 4, 3, PLUS_RGB(230, 60, 60));
        plus_gfx_fill_circle(cx + 4, cy - 5, 3, PLUS_RGB(240, 200, 40));
        plus_gfx_fill_circle(cx + 5, cy + 4, 3, PLUS_RGB(40, 116, 232));
        plus_gfx_fill_circle(cx - 3, cy + 5, 2, t->bg);
        break;
    case ICON_ANIM:
        plus_gfx_rect(x + 2, y + 1, 28, 22, fg);
        triangle_right(x + 12, y + 5, 15, a);
        break;
    case ICON_CODE:
        /* Cadenas */
        plus_gfx_circle(cx, cy - 4, 7, fg);
        plus_gfx_circle(cx, cy - 4, 6, fg);
        plus_gfx_fill_rect(cx - 10, cy - 2, 21, 14, a);
        plus_gfx_fill_rect(cx - 1, cy + 2, 3, 6, t->accent_fg);
        break;
    case ICON_SAVE:
        /* Disquette */
        plus_gfx_fill_rect(x + 6, y, 21, 24, a);
        plus_gfx_fill_rect(x + 10, y + 2, 13, 8, t->accent_fg);
        plus_gfx_fill_rect(x + 18, y + 3, 3, 6, a);
        plus_gfx_fill_rect(x + 9, y + 14, 15, 8, t->panel);
        break;
    case ICON_KEYS:
        plus_gfx_rect(x, y + 3, 32, 18, fg);
        for(int r = 0; r < 3; r++)
            for(int c = 0; c < 6; c++)
                plus_gfx_fill_rect(x + 3 + c * 5, y + 6 + r * 5, 3, 3, a);
        break;
    case ICON_SCREEN: {
        plus_gfx_rect(x, y, 32, 20, fg);
        static plus_color_t const bars[5] = {
            PLUS_RGB(230, 60, 60), PLUS_RGB(240, 200, 40), PLUS_RGB(60, 180, 80),
            PLUS_RGB(40, 116, 232), PLUS_WHITE };
        for(int i = 0; i < 5; i++)
            plus_gfx_fill_rect(x + 2 + i * 6, y + 2, 6, 16, bars[i]);
        plus_gfx_fill_rect(cx - 5, y + 21, 11, 3, fg);
        break;
    }
    default:
        plus_gfx_rect(x, y, 32, 24, fg);
        break;
    }
}
