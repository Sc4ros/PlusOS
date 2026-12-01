// Lanceur PlusOS : test du clavier, test de l'écran, démo du SDK et jeu
// bonus « Étoiles ».
#include "lc.h"
#include "scene.h"
#include <stdio.h>
#include <string.h>

/* ===== Test du clavier =====
   Toutes les touches sont reçues, HOME compris. BACK deux fois de suite pour
   quitter. */

static bool kt_held[PLUS_KEY_COUNT];
static plus_event_t kt_last;
static unsigned kt_events;
static bool kt_back_once;

static void keytest_enter(void)
{
    memset(kt_held, 0, sizeof kt_held);
    memset(&kt_last, 0, sizeof kt_last);
    kt_events = 0;
    kt_back_once = false;
}

static void keytest_key(plus_event_t const *ev)
{
    int k = (int)ev->key;
    if(k <= 0 || k >= PLUS_KEY_COUNT) return;
    if(ev->type == PLUS_EV_DOWN) kt_held[k] = true;
    if(ev->type == PLUS_EV_UP) kt_held[k] = false;
    kt_last = *ev;
    kt_events++;

    if(ev->type != PLUS_EV_DOWN) return;
    if(ev->key == PLUS_KEY_BACK) {
        if(kt_back_once) { nav_pop(); return; }
        kt_back_once = true;
    }
    else {
        kt_back_once = false;
    }
}

static void keytest_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Test du clavier", "Keyboard test"));

    int cols = 7, cw = PLUS_SAFE_W / cols, ch = 16;
    int y0 = PLUS_UI_TOP + 2;
    for(int k = 1; k < PLUS_KEY_COUNT; k++) {
        int i = k - 1;
        int x = PLUS_SAFE_X + (i % cols) * cw, y = y0 + (i / cols) * ch;
        bool on = kt_held[k];
        if(on) plus_gfx_fill_rect(x + 1, y, cw - 2, ch - 2, t->accent);
        else plus_gfx_rect(x + 1, y, cw - 2, ch - 2, t->border);
        struct plus_text_style st = {
            on ? t->accent_fg : t->fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + cw / 2, y + 3, &st, plus_key_name((plus_key_t)k));
    }

    int y = y0 + ((PLUS_KEY_COUNT - 2) / cols + 1) * ch + 6;
    if(kt_events > 0) {
        static char const *const types[] = { "-", "DOWN", "UP", "REPEAT" };
        plus_textf(PLUS_SAFE_X + 8, y, t->fg, "%s %s  (id %s, n° %d)  %s : %u",
            types[kt_last.type], plus_key_name(kt_last.key), plus_key_id(kt_last.key),
            (int)kt_last.key, PLUS_TR("événements", "events"), kt_events);
    }
    else {
        plus_text(PLUS_SAFE_X + 8, y, t->muted,
            PLUS_TR("Appuie sur une touche.", "Press a key."));
    }
    plus_ui_hint(kt_back_once
        ? PLUS_TR("BACK encore une fois pour quitter", "BACK once more to quit")
        : PLUS_TR("BACK deux fois pour quitter", "BACK twice to quit"));
}

lc_screen_t const screen_keytest = {
    .enter = keytest_enter, .key = keytest_key, .draw = keytest_draw,
    .raw_keys = true,
};

/* ===== Test de l'écran =====
   ← → ou OK : page suivante. BACK : quitter. */

#define ST_PAGES 8
static int st_page;

static void screentest_enter(void)
{
    st_page = 0;
}

static void screentest_key(plus_event_t const *ev)
{
    switch(ev->key) {
    case PLUS_KEY_BACK: nav_pop(); break;
    case PLUS_KEY_LEFT: st_page = (st_page + ST_PAGES - 1) % ST_PAGES; break;
    case PLUS_KEY_RIGHT: case PLUS_KEY_OK: case PLUS_KEY_EXE:
        st_page = (st_page + 1) % ST_PAGES;
        break;
    default: break;
    }
}

static void screentest_draw(void)
{
    static plus_color_t const solid[5] = {
        PLUS_WHITE, PLUS_BLACK, PLUS_RED, PLUS_GREEN, PLUS_BLUE };

    switch(st_page) {
    case 0: {
        /* Bords de l'écran entier et de la zone sûre, grille de 20 px. */
        plus_gfx_clear(PLUS_BLACK);
        for(int x = 0; x < PLUS_W; x += 20) plus_gfx_vline(x, 0, PLUS_H - 1, PLUS_RGB(40, 40, 40));
        for(int y = 0; y < PLUS_H; y += 20) plus_gfx_hline(0, PLUS_W - 1, y, PLUS_RGB(40, 40, 40));
        plus_gfx_rect(0, 0, PLUS_W, PLUS_H, PLUS_RED);
        plus_gfx_rect(PLUS_SAFE_X, PLUS_SAFE_Y, PLUS_SAFE_W, PLUS_SAFE_H, PLUS_GREEN);
        struct plus_text_style st = { PLUS_WHITE, PLUS_BLACK, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(PLUS_W / 2, 90, &st,
            PLUS_TR("Rouge : écran entier 396 x 224", "Red: full screen 396 x 224"));
        plus_text_ex(PLUS_W / 2, 102, &st,
            PLUS_TR("Vert : zone sûre 384 x 216", "Green: safe area 384 x 216"));
        plus_text_ex(PLUS_W / 2, 120, &st,
            PLUS_TR("← → page   BACK quitter", "← → page   BACK quit"));
        break;
    }
    case 1: {
        /* Barres de couleur et dégradés. */
        static plus_color_t const bars[8] = {
            PLUS_WHITE, PLUS_RGB(255, 255, 0), PLUS_RGB(0, 255, 255), PLUS_GREEN,
            PLUS_RGB(255, 0, 255), PLUS_RED, PLUS_BLUE, PLUS_BLACK };
        plus_gfx_clear(PLUS_BLACK);
        int bw = (PLUS_W + 7) / 8;
        for(int i = 0; i < 8; i++) plus_gfx_fill_rect(i * bw, 0, bw, 100, bars[i]);
        for(int x = 0; x < PLUS_W; x++) {
            int v = x * 255 / (PLUS_W - 1);
            plus_gfx_vline(x, 104, 131, PLUS_RGB(v, 0, 0));
            plus_gfx_vline(x, 134, 161, PLUS_RGB(0, v, 0));
            plus_gfx_vline(x, 164, 191, PLUS_RGB(0, 0, v));
            plus_gfx_vline(x, 194, 223, PLUS_RGB(v, v, v));
        }
        break;
    }
    case 2:
        /* Damier d'un pixel : révèle le flou et les lignes mortes. */
        for(int y = 0; y < PLUS_H; y++)
            for(int x = 0; x < PLUS_W; x++)
                plus_gfx_pixel(x, y, ((x ^ y) & 1) ? PLUS_WHITE : PLUS_BLACK);
        break;
    default:
        /* Couleurs unies : pixels morts ou bloqués. */
        plus_gfx_clear(solid[st_page - 3]);
        break;
    }
}

lc_screen_t const screen_screentest = {
    .enter = screentest_enter, .key = screentest_key, .draw = screentest_draw,
};

/* ===== Démo du SDK (même scène que apps/sdkdemo) ===== */

static struct demo_state demo;
static plus_lang_t demo_lang;

static void demo_enter(void)
{
    scene_init(&demo);
    demo_lang = plus_i18n_lang();
    int32_t value = 0;
    if(plus_save_get("SDKDEMO", &value, sizeof value, NULL) == (long)sizeof value)
        demo.counter = (int)value;
}

static void demo_leave(void)
{
    /* OK change la langue dans la démo seulement. */
    plus_i18n_set_lang(demo_lang);
}

static void demo_key(plus_event_t const *ev)
{
    if(ev->key == PLUS_KEY_EXE) {
        int32_t value = demo.counter;
        bool ok = plus_save_put("SDKDEMO", 1, &value, sizeof value) &&
                  plus_save_commit() == PLUS_SAVE_OK;
        demo.status = ok ? PLUS_TR("Sauvegardé.", "Saved.") : plus_tr(PLUS_STR_SAVE_ERROR);
        return;
    }
    if(ev->type == PLUS_EV_DOWN) demo.status = NULL;
    if(!scene_key(&demo, ev->key)) nav_pop();
}

static bool demo_tick(uint32_t now)
{
    (void)now;
    demo.frame++;
    return true;
}

static void demo_draw(void)
{
    scene_draw(&demo);
}

lc_screen_t const screen_demo = {
    .enter = demo_enter, .leave = demo_leave, .key = demo_key,
    .draw = demo_draw, .tick = demo_tick,
};

/* ===== Jeu bonus : Étoiles =====
   Un champ d'étoiles en 3D. ↑ ↓ : vitesse. BACK : quitter. */

#define STAR_COUNT 96

static struct { int32_t x, y, z; } stars[STAR_COUNT];
static uint32_t star_seed;
static int star_speed;
static uint32_t star_last;

static int32_t rnd(int32_t range)
{
    star_seed = star_seed * 1103515245u + 12345u;
    return (int32_t)((star_seed >> 8) % (uint32_t)range);
}

static void star_reset(int i)
{
    stars[i].x = rnd(2000) - 1000;
    stars[i].y = rnd(1200) - 600;
    stars[i].z = 64 + rnd(960);
}

static void stars_enter(void)
{
    star_seed = 2024;
    star_speed = 8;
    star_last = plus_time_ms();
    for(int i = 0; i < STAR_COUNT; i++) star_reset(i);
}

static void stars_key(plus_event_t const *ev)
{
    switch(ev->key) {
    case PLUS_KEY_BACK: nav_pop(); break;
    case PLUS_KEY_UP: if(star_speed < 32) star_speed++; break;
    case PLUS_KEY_DOWN: if(star_speed > 1) star_speed--; break;
    default: break;
    }
}

static bool stars_tick(uint32_t now)
{
    if(now - star_last < 33) return false;
    star_last = now;
    for(int i = 0; i < STAR_COUNT; i++) {
        stars[i].z -= star_speed;
        if(stars[i].z < 16) star_reset(i);
    }
    return true;
}

static void stars_draw(void)
{
    plus_gfx_clear(PLUS_RGB(4, 6, 20));
    for(int i = 0; i < STAR_COUNT; i++) {
        int x = PLUS_W / 2 + (int)(stars[i].x * 128 / stars[i].z);
        int y = PLUS_H / 2 + (int)(stars[i].y * 128 / stars[i].z);
        int b = 255 - (int)stars[i].z / 4;
        if(b < 40) b = 40;
        plus_color_t c = PLUS_RGB(b, b, b);
        if(stars[i].z < 200) plus_gfx_fill_rect(x, y, 2, 2, c);
        else plus_gfx_pixel(x, y, c);
    }
    struct plus_text_style st = { PLUS_RGB(150, 160, 200), PLUS_NONE, PLUS_ALIGN_LEFT, 1 };
    plus_text_ex(PLUS_SAFE_X + 4, PLUS_SAFE_Y + PLUS_SAFE_H - 12, &st,
        PLUS_TR("↑ ↓ vitesse   BACK quitter", "↑ ↓ speed   BACK quit"));
}

lc_screen_t const screen_stars = {
    .enter = stars_enter, .key = stars_key, .draw = stars_draw, .tick = stars_tick,
};
