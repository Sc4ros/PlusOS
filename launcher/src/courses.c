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
#define SAVE_VERSION 2

static struct pmd_doc doc;
static int current = -1;
static int scroll, target;
static bool toc_open;
static plus_ui_list_t toc;

/* Progression : position (pixels) et pourcentage lu, par fiche. Dans la
   sauvegarde, chaque fiche est repérée par une empreinte de son identifiant :
   ajouter ou retirer des fiches ne mélange pas les progressions. */
static struct { uint16_t pos; int8_t percent; } progress[LC_COURSES_MAX];

#define ENTRY 5

static uint16_t progress_key(int i)
{
    uint32_t h = 2166136261u;                     /* FNV-1a */
    for(char const *c = lc_courses[i].id; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
    return (uint16_t)((h ^ (h >> 16)) | 1);       /* jamais 0 (entrée vide) */
}

static int course_count(void)
{
    return lc_course_count < LC_COURSES_MAX ? lc_course_count : LC_COURSES_MAX;
}

static void load_progress(void)
{
    static uint8_t b[LC_COURSES_MAX * ENTRY];
    uint16_t version = 0;
    for(int i = 0; i < LC_COURSES_MAX; i++) { progress[i].pos = 0; progress[i].percent = -1; }
    long n = plus_save_get(SAVE_ID, b, sizeof b, &version);
    if(n < ENTRY || version != SAVE_VERSION) return;
    for(long e = 0; e + ENTRY <= n; e += ENTRY) {
        uint16_t key = (uint16_t)(b[e] | b[e + 1] << 8);
        if(!key) continue;
        for(int i = 0; i < course_count(); i++)
            if(progress_key(i) == key) {
                progress[i].pos = (uint16_t)(b[e + 2] | b[e + 3] << 8);
                progress[i].percent = (int8_t)b[e + 4];
                if(progress[i].percent > 100) progress[i].percent = -1;
                break;
            }
    }
}

static void store_progress(void)
{
    static uint8_t b[LC_COURSES_MAX * ENTRY];
    int k = 0;
    for(int i = 0; i < course_count(); i++) {
        if(progress[i].percent < 0) continue;          /* fiche jamais ouverte */
        uint16_t key = progress_key(i);
        uint8_t *e = &b[k * ENTRY];
        e[0] = (uint8_t)key;
        e[1] = (uint8_t)(key >> 8);
        e[2] = (uint8_t)progress[i].pos;
        e[3] = (uint8_t)(progress[i].pos >> 8);
        e[4] = (uint8_t)progress[i].percent;
        k++;
    }
    if(!k) return;
    if(!plus_save_put(SAVE_ID, SAVE_VERSION, b, (size_t)(k * ENTRY)) || plus_save_commit() != PLUS_SAVE_OK)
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


static char const *course_value(int i)
{
    static char buf[32];
    int p = lc_course_progress(i);
    char const *lv = lc_courses[i].level;
    if(p < 0) snprintf(buf, sizeof buf, "%s · %s", lv, PLUS_TR("Nouveau", "New"));
    else if(p >= 100) snprintf(buf, sizeof buf, "%s · %s", lv, PLUS_TR("Terminé", "Done"));
    else snprintf(buf, sizeof buf, PLUS_TR("%s · Lu à %d %%", "%s · %d %% read"), lv, p);
    return buf;
}

/* Une fonction par fiche : les tuiles n'ont pas de paramètre. */
#define OPEN(n) static void open_##n(void) { lc_open_course(n); }
#define VALUE(n) static char const *value_##n(void) { return course_value(n); }

OPEN(0) OPEN(1) OPEN(2) OPEN(3) OPEN(4) OPEN(5) OPEN(6) OPEN(7)
OPEN(8) OPEN(9) OPEN(10) OPEN(11) OPEN(12) OPEN(13) OPEN(14) OPEN(15)
OPEN(16) OPEN(17) OPEN(18) OPEN(19) OPEN(20) OPEN(21) OPEN(22) OPEN(23)
OPEN(24) OPEN(25) OPEN(26) OPEN(27) OPEN(28) OPEN(29) OPEN(30) OPEN(31)
OPEN(32) OPEN(33) OPEN(34) OPEN(35) OPEN(36) OPEN(37) OPEN(38) OPEN(39)
OPEN(40) OPEN(41) OPEN(42) OPEN(43) OPEN(44) OPEN(45) OPEN(46) OPEN(47)
OPEN(48) OPEN(49) OPEN(50) OPEN(51) OPEN(52) OPEN(53) OPEN(54) OPEN(55)
OPEN(56) OPEN(57) OPEN(58) OPEN(59) OPEN(60) OPEN(61) OPEN(62) OPEN(63)
VALUE(0) VALUE(1) VALUE(2) VALUE(3) VALUE(4) VALUE(5) VALUE(6) VALUE(7)
VALUE(8) VALUE(9) VALUE(10) VALUE(11) VALUE(12) VALUE(13) VALUE(14) VALUE(15)
VALUE(16) VALUE(17) VALUE(18) VALUE(19) VALUE(20) VALUE(21) VALUE(22) VALUE(23)
VALUE(24) VALUE(25) VALUE(26) VALUE(27) VALUE(28) VALUE(29) VALUE(30) VALUE(31)
VALUE(32) VALUE(33) VALUE(34) VALUE(35) VALUE(36) VALUE(37) VALUE(38) VALUE(39)
VALUE(40) VALUE(41) VALUE(42) VALUE(43) VALUE(44) VALUE(45) VALUE(46) VALUE(47)
VALUE(48) VALUE(49) VALUE(50) VALUE(51) VALUE(52) VALUE(53) VALUE(54) VALUE(55)
VALUE(56) VALUE(57) VALUE(58) VALUE(59) VALUE(60) VALUE(61) VALUE(62) VALUE(63)

static void (*const opens[LC_COURSES_MAX])(void) = {
    open_0, open_1, open_2, open_3, open_4, open_5, open_6, open_7,
    open_8, open_9, open_10, open_11, open_12, open_13, open_14, open_15,
    open_16, open_17, open_18, open_19, open_20, open_21, open_22, open_23,
    open_24, open_25, open_26, open_27, open_28, open_29, open_30, open_31,
    open_32, open_33, open_34, open_35, open_36, open_37, open_38, open_39,
    open_40, open_41, open_42, open_43, open_44, open_45, open_46, open_47,
    open_48, open_49, open_50, open_51, open_52, open_53, open_54, open_55,
    open_56, open_57, open_58, open_59, open_60, open_61, open_62, open_63,
};
static char const *(*const values[LC_COURSES_MAX])(void) = {
    value_0, value_1, value_2, value_3, value_4, value_5, value_6, value_7,
    value_8, value_9, value_10, value_11, value_12, value_13, value_14, value_15,
    value_16, value_17, value_18, value_19, value_20, value_21, value_22, value_23,
    value_24, value_25, value_26, value_27, value_28, value_29, value_30, value_31,
    value_32, value_33, value_34, value_35, value_36, value_37, value_38, value_39,
    value_40, value_41, value_42, value_43, value_44, value_45, value_46, value_47,
    value_48, value_49, value_50, value_51, value_52, value_53, value_54, value_55,
    value_56, value_57, value_58, value_59, value_60, value_61, value_62, value_63,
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
