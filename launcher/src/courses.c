// Lanceur PlusOS : onglet Cours et lecteur de fiches.
//
// ↑ ↓ : défiler (en douceur). PAGE ▲ ▼ : une page. ← → : section précédente
// ou suivante. OK : sommaire. BACK : retour (la position est gardée).
#include "lc.h"
#include "pmd.h"
#include <stdio.h>
#include <string.h>

#define VIEW_TOP (PLUS_UI_BAR_H + 3)
#define VIEW_H (PLUS_UI_BOTTOM - VIEW_TOP - 2)
#define TEXT_X (PLUS_SAFE_X + 10)
#define TEXT_W (PLUS_SAFE_W - 26)

#define SAVE_ID "COURS"
#define SAVE_VERSION 1

static struct pmd_doc doc;
static int current = -1;
static int scroll, target;
static bool toc_open;
static plus_ui_list_t toc;

/* Progression : position (pixels) et pourcentage lu, par fiche. */
static struct { uint16_t pos; int8_t percent; } progress[LC_COURSES_MAX];

static void load_progress(void)
{
    uint8_t b[LC_COURSES_MAX * 3];
    uint16_t version = 0;
    for(int i = 0; i < LC_COURSES_MAX; i++) { progress[i].pos = 0; progress[i].percent = -1; }
    long n = plus_save_get(SAVE_ID, b, sizeof b, &version);
    if(n == (long)sizeof b && version == SAVE_VERSION)
        for(int i = 0; i < LC_COURSES_MAX; i++) {
            progress[i].pos = (uint16_t)(b[3 * i] | b[3 * i + 1] << 8);
            progress[i].percent = (int8_t)b[3 * i + 2];
            if(progress[i].percent > 100) progress[i].percent = -1;
        }
}

static void store_progress(void)
{
    uint8_t b[LC_COURSES_MAX * 3];
    for(int i = 0; i < LC_COURSES_MAX; i++) {
        b[3 * i] = (uint8_t)progress[i].pos;
        b[3 * i + 1] = (uint8_t)(progress[i].pos >> 8);
        b[3 * i + 2] = (uint8_t)progress[i].percent;
    }
    if(!plus_save_put(SAVE_ID, SAVE_VERSION, b, sizeof b) || plus_save_commit() != PLUS_SAVE_OK)
        plus_log("Progression des cours non sauvegardée");
}

int lc_course_progress(int i)
{
    load_progress();   /* relu à chaque fois : la sauvegarde a pu changer */
    if(i < 0 || i >= LC_COURSES_MAX) return -1;
    return progress[i].percent;
}

static int max_scroll(void)
{
    int m = doc.height - VIEW_H;
    return m > 0 ? m : 0;
}

static int clamp_scroll(int s)
{
    if(s < 0) return 0;
    if(s > max_scroll()) return max_scroll();
    return s;
}

static int percent(void)
{
    if(max_scroll() == 0) return 100;
    return (scroll * 100 + max_scroll() / 2) / max_scroll();
}

void lc_open_course(int i)
{
    if(i < 0 || i >= lc_course_count) return;
    load_progress();   /* relu à chaque fois : la sauvegarde a pu changer */
    current = i;
    nav_push(&screen_course);
}

static void course_enter(void)
{
    pmd_layout(&doc, lc_courses[current].text, TEXT_W);
    scroll = target = clamp_scroll(progress[current].pos);
    toc_open = false;
}

static void course_leave(void)
{
    if(current < 0) return;
    int pc = percent();
    /* On garde le meilleur pourcentage atteint, et la dernière position. */
    if(pc < progress[current].percent) pc = progress[current].percent;
    if(progress[current].pos != (uint16_t)target || progress[current].percent != pc) {
        progress[current].pos = (uint16_t)target;
        progress[current].percent = (int8_t)pc;
        store_progress();
    }
}

static void jump_section(int dir)
{
    /* Section suivante ou précédente par rapport au haut de l'écran. */
    int best = -1;
    for(int s = 0; s < doc.section_count; s++) {
        int y = doc.lines[doc.sections[s]].y;
        if(dir > 0 && y > target + 2) { best = y; break; }
        if(dir < 0 && y < target - 2) best = y;
    }
    if(dir < 0 && best < 0) best = 0;
    if(best >= 0) target = clamp_scroll(best);
}

static void toc_item(int i, char const **label, char const **value, void *ctx)
{
    static char buf[2][48];
    (void)ctx;
    (void)value;
    *label = pmd_section_name(&doc, i, buf[i & 1], sizeof buf[0]);
}

static void course_key(plus_event_t const *ev)
{
    if(toc_open) {
        plus_ui_action_t a = plus_ui_list_key(&toc, ev->key);
        if(a == PLUS_UI_BACK) toc_open = false;
        else if(a == PLUS_UI_CHOSEN && ev->type == PLUS_EV_DOWN) {
            target = clamp_scroll(doc.lines[doc.sections[toc.sel]].y);
            toc_open = false;
        }
        return;
    }
    switch(ev->key) {
    case PLUS_KEY_UP: target = clamp_scroll(target - 18); break;
    case PLUS_KEY_DOWN: target = clamp_scroll(target + 18); break;
    case PLUS_KEY_PAGE_UP: target = clamp_scroll(target - (VIEW_H - 24)); break;
    case PLUS_KEY_PAGE_DOWN: target = clamp_scroll(target + (VIEW_H - 24)); break;
    case PLUS_KEY_LEFT: if(ev->type == PLUS_EV_DOWN) jump_section(-1); break;
    case PLUS_KEY_RIGHT: if(ev->type == PLUS_EV_DOWN) jump_section(1); break;
    case PLUS_KEY_OK: case PLUS_KEY_EXE:
        if(ev->type != PLUS_EV_DOWN || doc.section_count == 0) break;
        plus_ui_list_init(&toc, doc.section_count, 8);
        /* Le sommaire s'ouvre sur la section en cours de lecture. */
        for(int s = 0; s < doc.section_count; s++)
            if(doc.lines[doc.sections[s]].y <= target + 2) toc.sel = s;
        if(toc.sel >= toc.visible) toc.top = toc.sel - toc.visible + 1;
        toc_open = true;
        break;
    case PLUS_KEY_BACK: nav_pop(); break;
    default: break;
    }
}

/* Défilement en douceur : la moitié du chemin restant à chaque image. */
static bool course_tick(uint32_t now)
{
    (void)now;
    if(scroll == target) return false;
    int d = (target - scroll) / 2;
    if(d == 0) d = target > scroll ? 1 : -1;
    scroll += d;
    return true;
}

void lc_course_settle(void)
{
    scroll = target;
}

static void course_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_gfx_clear(t->panel);
    lc_bar(lc_courses[current].title);

    pmd_draw(&doc, TEXT_X, VIEW_TOP, VIEW_H, scroll);

    /* Barre de progression sous la barre du haut, barre de défilement à droite */
    plus_gfx_fill_rect(0, PLUS_UI_BAR_H - 1, PLUS_W * percent() / 100, 1, t->accent);
    if(max_scroll() > 0) {
        int track = VIEW_H, x = PLUS_SAFE_X + PLUS_SAFE_W - 5;
        int thumb = track * VIEW_H / doc.height;
        if(thumb < 10) thumb = 10;
        int ty = VIEW_TOP + (track - thumb) * scroll / max_scroll();
        plus_gfx_fill_round_rect(x, VIEW_TOP, 3, track, 1, plus_color_mix(t->panel, t->border, 160));
        plus_gfx_fill_round_rect(x, ty, 3, thumb, 1, t->accent);
    }

    char hint[64];
    snprintf(hint, sizeof hint, "%d %%", percent());
    plus_ui_hint(PLUS_TR("↑↓ défiler  ← → section  OK sommaire",
                         "↑↓ scroll  ← → section  OK contents"));
    struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
    plus_text_ex(PLUS_SAFE_X + PLUS_SAFE_W - 4, PLUS_UI_BOTTOM + 2, &st, hint);

    if(toc_open) {
        plus_ui_dim();
        int w = 260, h = 24 + toc.visible * PLUS_UI_ROW_H + 6;
        if(toc.count < toc.visible) h = 24 + toc.count * PLUS_UI_ROW_H + 6;
        int x = (PLUS_W - w) / 2, y = (PLUS_H - h) / 2;
        plus_gfx_fill_round_rect(x + 2, y + 3, w, h, 7, plus_color_mix(t->bg, PLUS_BLACK, 90));
        plus_gfx_fill_round_rect(x, y, w, h, 7, t->accent);
        plus_gfx_fill_round_rect(x + 1, y + 16, w - 2, h - 17, 6, t->panel);
        plus_gfx_fill_rect(x + 1, y + 16, w - 2, 6, t->panel);
        struct plus_text_style ts = { t->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + w / 2, y + 4, &ts, PLUS_TR("Sommaire", "Contents"));
        plus_ui_list_draw(&toc, x + 4, y + 22, w - 8, toc_item, NULL);
    }
}

lc_screen_t const screen_course = {
    .enter = course_enter, .leave = course_leave, .key = course_key,
    .draw = course_draw, .tick = course_tick,
};

/* --- Tuiles de l'onglet Cours --- */

#define OPEN(n) static void open_##n(void) { lc_open_course(n); }
#define VALUE(n) static char const *value_##n(void) { return course_value(n); }

static char const *course_value(int i)
{
    static char buf[24];
    int p = lc_course_progress(i);
    if(p < 0) return PLUS_TR("Nouveau", "New");
    if(p >= 100) return PLUS_TR("Terminé", "Done");
    snprintf(buf, sizeof buf, PLUS_TR("Lu à %d %%", "%d %% read"), p);
    return buf;
}

OPEN(0) OPEN(1) OPEN(2) OPEN(3) OPEN(4) OPEN(5) OPEN(6) OPEN(7)
OPEN(8) OPEN(9) OPEN(10) OPEN(11) OPEN(12) OPEN(13) OPEN(14) OPEN(15)
VALUE(0) VALUE(1) VALUE(2) VALUE(3) VALUE(4) VALUE(5) VALUE(6) VALUE(7)
VALUE(8) VALUE(9) VALUE(10) VALUE(11) VALUE(12) VALUE(13) VALUE(14) VALUE(15)

static void (*const opens[LC_COURSES_MAX])(void) = {
    open_0, open_1, open_2, open_3, open_4, open_5, open_6, open_7,
    open_8, open_9, open_10, open_11, open_12, open_13, open_14, open_15,
};
static char const *(*const values[LC_COURSES_MAX])(void) = {
    value_0, value_1, value_2, value_3, value_4, value_5, value_6, value_7,
    value_8, value_9, value_10, value_11, value_12, value_13, value_14, value_15,
};

int courses_list(lc_app_t const **out, int max)
{
    static lc_app_t apps[LC_COURSES_MAX];
    int n = lc_course_count < LC_COURSES_MAX ? lc_course_count : LC_COURSES_MAX;
    for(int i = 0; i < n; i++) {
        lc_app_t a = { lc_courses[i].title, lc_courses[i].title, CAT_COURSES,
                       lc_courses[i].icon, 0, opens[i], values[i], NULL };
        apps[i] = a;
    }
    int k = 0;
    for(int i = 0; i < n && k < max; i++) out[k++] = &apps[i];
    return k;
}
