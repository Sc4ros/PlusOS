// Lanceur PlusOS : démarrage, messages, confirmation, menu secret, code,
// sauvegardes, à propos et journal.
#include "lc.h"
#include <stdio.h>
#include <string.h>

/* ===== Animation de démarrage (moins d'une seconde, touche = passer) ===== */

#define BOOT_MS 900
#define BOOT_STEPS 36   /* une image toutes les 25 ms */

static uint32_t boot_start;
static int boot_step;   /* progression de 0 à BOOT_STEPS */

static void boot_enter(void)
{
    boot_start = plus_time_ms();
    boot_step = 0;
}

static void boot_key(plus_event_t const *ev)
{
    (void)ev;
    nav_pop();
}

static bool boot_tick(uint32_t now)
{
    uint32_t t = now - boot_start;
    if(t >= BOOT_MS) {
        nav_pop();
        return true;
    }
    int step = (int)(t * BOOT_STEPS / BOOT_MS);
    if(step == boot_step) return false;
    boot_step = step;
    return true;
}

/* Mélange de deux couleurs RGB565 : k = 0 donne a, k = 256 donne b. */
static plus_color_t mix(plus_color_t a, plus_color_t b, int k)
{
    if(k <= 0) return a;
    if(k >= 256) return b;
    int r = (((a >> 11) & 31) * (256 - k) + ((b >> 11) & 31) * k) >> 8;
    int g = (((a >> 5) & 63) * (256 - k) + ((b >> 5) & 63) * k) >> 8;
    int bl = ((a & 31) * (256 - k) + (b & 31) * k) >> 8;
    return (plus_color_t)((r << 11) | (g << 5) | bl);
}

/* Avancement 0..256 d'une étape entre first et last, ralenti à la fin. */
static int ease(int step, int first, int last)
{
    if(step <= first) return 0;
    if(step >= last) return 256;
    int p = (step - first) * 256 / (last - first);
    int q = 256 - p;
    return 256 - q * q / 256 * q / 256;   /* 1 - (1 - p)^3 */
}

static void boot_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_color_t bg = t->bar_bg;
    plus_color_t deep = mix(bg, PLUS_BLACK, 110);

    /* Fond en dégradé vertical. */
    for(int y = 0; y < PLUS_H; y++)
        plus_gfx_hline(0, PLUS_W - 1, y, mix(bg, deep, y * 256 / PLUS_H));

    int cx = PLUS_W / 2, cy = 74, b = 14;

    /* Halo qui s'élargit quand le « + » se forme. */
    if(boot_step >= 14) {
        int k = boot_step - 14;
        int r = 18 + k * 7;
        plus_color_t c = mix(t->accent, bg, 60 + k * 9);
        plus_gfx_circle(cx, cy, r, c);
        plus_gfx_circle(cx, cy, r + 1, mix(c, bg, 128));
    }

    /* Cinq blocs arrivent des quatre côtés et forment le « + ». */
    static struct { int dx, dy, from_x, from_y; } const blocks[5] = {
        { 0, -1, 0, -1 }, { 1, 0, 1, 0 }, { 0, 1, 0, 1 }, { -1, 0, -1, 0 }, { 0, 0, 0, 0 },
    };
    static plus_color_t const colors[5] = {
        PLUS_RGB(240, 80, 90), PLUS_RGB(250, 196, 60), PLUS_RGB(70, 200, 120),
        PLUS_RGB(70, 150, 255), PLUS_WHITE,
    };
    for(int i = 0; i < 5; i++) {
        int e = ease(boot_step, i * 2, 12 + i * 2);
        if(e == 0 && i < 4) continue;
        int tx = cx + blocks[i].dx * (b + 2) - b / 2;
        int ty = cy + blocks[i].dy * (b + 2) - b / 2;
        int dist = 200 * (256 - e) / 256;
        int x = tx + blocks[i].from_x * dist, y = ty + blocks[i].from_y * dist;
        if(i == 4) {
            /* Le centre apparaît en grandissant. */
            int s = b * e / 256;
            if(s <= 0) continue;
            plus_gfx_fill_rect(cx - s / 2, cy - s / 2, s, s, colors[i]);
            continue;
        }
        plus_gfx_fill_rect(x, y, b, b, colors[i]);
    }

    /* « PlusOS » lettre par lettre, chaque lettre tombe de quelques pixels. */
    static char const name[] = "PlusOS";
    int scale = 3, cw = PLUS_FONT_W * scale;
    int len = (int)sizeof name - 1;
    int x0 = cx - len * cw / 2;
    for(int i = 0; i < len; i++) {
        int e = ease(boot_step, 12 + i * 2, 18 + i * 2);
        if(e == 0) continue;
        char letter[2] = { name[i], 0 };
        struct plus_text_style st = { mix(bg, t->bar_fg, e), PLUS_NONE, PLUS_ALIGN_LEFT,
            (uint8_t)scale };
        plus_text_ex(x0 + i * cw, 112 - 8 * (256 - e) / 256, &st, letter);
    }

    /* Sous-titre et version, en fondu. */
    int e = ease(boot_step, 22, 32);
    if(e > 0) {
        struct plus_text_style st = { mix(bg, t->muted, e), PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(cx, 150, &st, PLUS_TR("Jeux  -  Cours  -  Outils",
                                           "Games  -  Courses  -  Tools"));
        plus_text_ex(cx, 164, &st, "v" PLUSOS_VERSION);
    }

    /* Barre de progression fine. */
    int w = 160 * boot_step / BOOT_STEPS;
    plus_gfx_fill_rect(cx - 80, PLUS_H - 26, 160, 2, mix(bg, t->muted, 60));
    plus_gfx_fill_rect(cx - 80, PLUS_H - 26, w, 2, t->accent);
}

lc_screen_t const screen_boot = {
    .enter = boot_enter, .key = boot_key, .draw = boot_draw, .tick = boot_tick,
};

/* ===== File de messages ===== */

#define MSG_MAX 4

static struct { char title[40]; char text[240]; } messages[MSG_MAX];
static int msg_count = 0;

void lc_message(char const *title, char const *text)
{
    if(msg_count == MSG_MAX) return;
    snprintf(messages[msg_count].title, sizeof messages[0].title, "%s", title);
    snprintf(messages[msg_count].text, sizeof messages[0].text, "%s", text);
    msg_count++;
    if(nav_top() != &screen_message) nav_push(&screen_message);
    else nav_dirty();
}

static void message_key(plus_event_t const *ev)
{
    if(ev->type != PLUS_EV_DOWN) return;
    if(ev->key != PLUS_KEY_OK && ev->key != PLUS_KEY_EXE && ev->key != PLUS_KEY_BACK)
        return;
    if(msg_count > 0) {
        memmove(messages, messages + 1, (size_t)(msg_count - 1) * sizeof *messages);
        msg_count--;
    }
    if(msg_count == 0) nav_pop();
}

static void message_draw(void)
{
    nav_draw_under();
    if(msg_count > 0)
        plus_ui_dialog(messages[0].title, messages[0].text,
            PLUS_TR("OK continuer", "OK continue"));
}

static void message_leave(void)
{
    msg_count = 0;
}

lc_screen_t const screen_message = {
    .key = message_key, .draw = message_draw, .leave = message_leave,
};

/* ===== Confirmation ===== */

static char confirm_title[40], confirm_text[200];
static void (*confirm_yes)(void);

void lc_confirm(char const *title, char const *text, void (*yes)(void))
{
    snprintf(confirm_title, sizeof confirm_title, "%s", title);
    snprintf(confirm_text, sizeof confirm_text, "%s", text);
    confirm_yes = yes;
    nav_push(&screen_confirm);
}

static void confirm_key(plus_event_t const *ev)
{
    if(ev->type != PLUS_EV_DOWN) return;
    if(ev->key == PLUS_KEY_OK || ev->key == PLUS_KEY_EXE) {
        void (*yes)(void) = confirm_yes;
        nav_pop();
        if(yes) yes();
    }
    else if(ev->key == PLUS_KEY_BACK) {
        nav_pop();
    }
}

static void confirm_draw(void)
{
    nav_draw_under();
    plus_ui_dialog(confirm_title, confirm_text,
        PLUS_TR("OK oui     BACK non", "OK yes     BACK no"));
}

lc_screen_t const screen_confirm = { .key = confirm_key, .draw = confirm_draw };

/* ===== Menu secret ===== */

enum { SEC_DEV, SEC_LOGS, SEC_BONUS, SEC_THEMES, SEC_KEYS, SEC_SCREEN, SEC_COUNT };

static plus_ui_list_t secret_list;

void lc_open_secret(void)
{
    plus_log("Menu secret ouvert");
    nav_push(&screen_secret);
}

static char const *unlock_value(int bit)
{
    return (settings.unlocked & bit) ? PLUS_TR("Débloqués", "Unlocked")
                                     : PLUS_TR("Verrouillés", "Locked");
}

static void secret_item(int i, char const **label, char const **value, void *ctx)
{
    (void)ctx;
    switch(i) {
    case SEC_DEV:
        *label = PLUS_TR("Mode développeur", "Developer mode");
        *value = settings.dev_mode ? plus_tr(PLUS_STR_YES) : plus_tr(PLUS_STR_NO);
        break;
    case SEC_LOGS: *label = PLUS_TR("Journal", "Log"); break;
    case SEC_BONUS:
        *label = PLUS_TR("Jeux bonus", "Bonus games");
        *value = unlock_value(LC_UNLOCK_BONUS);
        break;
    case SEC_THEMES:
        *label = PLUS_TR("Thèmes cachés", "Hidden themes");
        *value = unlock_value(LC_UNLOCK_THEMES);
        break;
    case SEC_KEYS: *label = PLUS_TR("Test du clavier", "Keyboard test"); break;
    case SEC_SCREEN: *label = PLUS_TR("Test de l'écran", "Screen test"); break;
    }
}

static void secret_enter(void)
{
    plus_ui_list_init(&secret_list, SEC_COUNT, 8);
}

static void toggle_unlock(int bit)
{
    settings.unlocked ^= (uint8_t)bit;
    if(!theme_available(settings.theme)) settings.theme = 0;
    settings_apply();
    settings_save();
}

static void secret_key(plus_event_t const *ev)
{
    plus_ui_action_t a = plus_ui_list_key(&secret_list, ev->key);
    if(a == PLUS_UI_BACK) { nav_pop(); return; }
    if(ev->type != PLUS_EV_DOWN) return;
    bool change = (a == PLUS_UI_CHOSEN || a == PLUS_UI_LEFT || a == PLUS_UI_RIGHT);
    if(!change) return;

    switch(secret_list.sel) {
    case SEC_DEV:
        settings.dev_mode = !settings.dev_mode;
        settings_save();
        break;
    case SEC_BONUS: toggle_unlock(LC_UNLOCK_BONUS); break;
    case SEC_THEMES: toggle_unlock(LC_UNLOCK_THEMES); break;
    case SEC_LOGS: if(a == PLUS_UI_CHOSEN) nav_push(&screen_logs); break;
    case SEC_KEYS: if(a == PLUS_UI_CHOSEN) nav_push(&screen_keytest); break;
    case SEC_SCREEN: if(a == PLUS_UI_CHOSEN) nav_push(&screen_screentest); break;
    }
}

static void secret_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Menu secret", "Secret menu"));
    plus_ui_list_draw(&secret_list, PLUS_SAFE_X + 4, PLUS_UI_TOP + 4,
        PLUS_SAFE_W - 8, secret_item, NULL);
    plus_ui_text_wrap(PLUS_SAFE_X + 8, PLUS_UI_BOTTOM - 26, PLUS_SAFE_W - 16,
        t->muted, PLUS_TR("Inaccessible en mode examen : PlusOS ne peut pas "
                          "être lancé pendant un examen.",
                          "Not available in exam mode: PlusOS cannot be "
                          "started during an exam."));
    plus_ui_hint(PLUS_TR("OK choisir  ← → changer  BACK retour",
                         "OK select  ← → change  BACK back"));
}

lc_screen_t const screen_secret = {
    .enter = secret_enter, .key = secret_key, .draw = secret_draw,
};

/* ===== Saisie du code (Réglages > Code) ===== */

static plus_key_t typed[LC_CODE_MAX];
static int typed_len;
static bool code_wrong;

static void code_enter(void)
{
    typed_len = 0;
    code_wrong = false;
}

static void code_key(plus_event_t const *ev)
{
    if(ev->type != PLUS_EV_DOWN) return;
    switch(ev->key) {
    case PLUS_KEY_BACK: nav_pop(); return;
    case PLUS_KEY_DEL:
        if(typed_len > 0) typed_len--;
        code_wrong = false;
        return;
    case PLUS_KEY_EXE:
        /* Un bon code s'ouvre dès sa dernière touche : EXE signale l'erreur. */
        code_wrong = true;
        typed_len = 0;
        plus_log("Code incorrect");
        return;
    default:
        break;
    }
    code_wrong = false;
    if(typed_len == LC_CODE_MAX) {
        memmove(typed, typed + 1, (LC_CODE_MAX - 1) * sizeof *typed);
        typed_len--;
    }
    typed[typed_len++] = ev->key;
    if(code_matches(&secret_code, typed, typed_len)) {
        typed_len = 0;
        nav_pop();
        lc_open_secret();
    }
}

static void code_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Code", "Code"));

    int y = PLUS_UI_TOP + 10;
    y += plus_ui_text_wrap(PLUS_SAFE_X + 10, y, PLUS_SAFE_W - 20, t->fg,
        PLUS_TR("Tape le code secret avec les touches de la calculatrice.",
                "Type the secret code with the calculator keys."));

    /* Une case par touche tapée, sans montrer laquelle. */
    int bx = PLUS_SAFE_X + 10;
    y += 14;
    for(int i = 0; i < LC_CODE_MAX; i++) {
        int x = bx + i * 22;
        if(i < typed_len) plus_gfx_fill_rect(x, y, 16, 16, t->accent);
        else plus_gfx_rect(x, y, 16, 16, t->border);
    }
    y += 30;
    if(code_wrong) {
        plus_text(PLUS_SAFE_X + 10, y, t->danger,
            PLUS_TR("Code incorrect.", "Wrong code."));
    }
    plus_ui_hint(PLUS_TR("DEL effacer  EXE valider  BACK retour",
                         "DEL erase  EXE confirm  BACK back"));
}

lc_screen_t const screen_code = {
    .enter = code_enter, .key = code_key, .draw = code_draw,
};

/* ===== Sauvegardes ===== */

static plus_ui_list_t saves_list;
static char saves_target[PLUS_SAVE_ID_MAX + 1];

static void saves_refresh(void)
{
    int sel = saves_list.sel;
    plus_ui_list_init(&saves_list, plus_save_count(), 7);
    /* Garde la ligne choisie, recalée si la liste a raccourci. */
    if(sel >= saves_list.count) sel = saves_list.count - 1;
    if(sel < 0) sel = 0;
    saves_list.sel = sel;
    saves_list.top = sel >= saves_list.visible ? sel - saves_list.visible + 1 : 0;
}

static void saves_enter(void)
{
    saves_list.sel = 0;
    saves_refresh();
}

static void saves_item(int i, char const **label, char const **value, void *ctx)
{
    (void)ctx;
    char const *id = plus_save_id(i);
    *label = id ? id : "?";
    *value = (id && plus_save_is_corrupt(id)) ? PLUS_TR("abîmée", "damaged") : "OK";
}

static void saves_do_reset(void)
{
    plus_save_reset(saves_target);
    plus_save_status_t s = plus_save_commit();
    plus_log("Section %s effacée (%d)", saves_target, (int)s);
    if(!strcmp(saves_target, LC_SAVE_ID)) {
        settings_defaults(&settings);
        settings_apply();
    }
    saves_refresh();
    if(s != PLUS_SAVE_OK)
        lc_message(plus_tr(PLUS_STR_SAVE_ERROR),
            PLUS_TR("L'écriture de PLUSOS.SAV a échoué.", "Writing PLUSOS.SAV failed."));
}

static void saves_key(plus_event_t const *ev)
{
    plus_ui_action_t a = plus_ui_list_key(&saves_list, ev->key);
    if(a == PLUS_UI_BACK) { nav_pop(); return; }
    if(a != PLUS_UI_CHOSEN || ev->type != PLUS_EV_DOWN) return;

    char const *id = plus_save_id(saves_list.sel);
    if(!id) return;
    snprintf(saves_target, sizeof saves_target, "%s", id);
    static char text[120];
    snprintf(text, sizeof text,
        PLUS_TR("Effacer la sauvegarde « %s » ? Les autres ne sont pas touchées.",
                "Delete the save \"%s\"? The others are kept."), id);
    lc_confirm(PLUS_TR("Effacer", "Delete"), text, saves_do_reset);
}

static char const *status_text(plus_save_status_t s)
{
    switch(s) {
    case PLUS_SAVE_OK: return PLUS_TR("lue sans erreur", "read without error");
    case PLUS_SAVE_NEW: return PLUS_TR("aucun fichier au démarrage", "no file at startup");
    case PLUS_SAVE_RECOVERED: return PLUS_TR("récupérée après une coupure", "recovered after an interruption");
    case PLUS_SAVE_PARTIAL: return PLUS_TR("en partie abîmée", "partly damaged");
    case PLUS_SAVE_BROKEN: return PLUS_TR("illisible", "unreadable");
    default: return PLUS_TR("erreur de lecture", "read error");
    }
}

static void saves_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Sauvegardes", "Saves"));

    int x = PLUS_SAFE_X + 8, y = PLUS_UI_TOP + 4;
    plus_textf(x, y, t->fg, "PLUSOS.SAV : %lu %s", (unsigned long)plus_save_file_size(),
        PLUS_TR("octets", "bytes"));
    plus_textf(x, y + 12, t->muted, "%s : %s", PLUS_TR("Au démarrage", "At startup"),
        status_text(lc_save_status));

    if(saves_list.count == 0) {
        plus_text(x, y + 36, t->muted, PLUS_TR("Aucune sauvegarde.", "No saves."));
    }
    else {
        plus_ui_list_draw(&saves_list, PLUS_SAFE_X + 4, y + 30, PLUS_SAFE_W - 8,
            saves_item, NULL);
    }
    plus_ui_hint(PLUS_TR("OK effacer une sauvegarde  BACK retour",
                         "OK delete a save  BACK back"));
}

lc_screen_t const screen_saves = {
    .enter = saves_enter, .key = saves_key, .draw = saves_draw,
};

/* ===== À propos ===== */

static void about_key(plus_event_t const *ev)
{
    if(ev->key == PLUS_KEY_BACK || ev->key == PLUS_KEY_OK || ev->key == PLUS_KEY_EXE)
        nav_pop();
}

static void about_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("À propos", "About"));

    int x = PLUS_SAFE_X + 8, vx = x + 130, y = PLUS_UI_TOP + 6;
    char buf[64];

#define ROW(label, value) do { \
        plus_text(x, y, t->muted, label); \
        plus_text(vx, y, t->fg, value); \
        y += 13; \
    } while(0)

    ROW("PlusOS", "v" PLUSOS_VERSION);
    ROW("PlusSDK", "v" PLUS_SDK_VERSION);
    ROW(PLUS_TR("Appareil", "Device"), plus_platform_name());
    if(plus_platform() == PLUS_PLATFORM_CALC)
        snprintf(buf, sizeof buf, "%s (%s)", plus_sys_os_version(),
            plus_sys_os_tested() ? PLUS_TR("testé", "tested")
                                 : PLUS_TR("non testé", "not tested"));
    else
        snprintf(buf, sizeof buf, "%s", plus_sys_os_version());
    ROW("OS", buf);
    int32_t mem = plus_sys_mem_free();
    if(mem >= 0) snprintf(buf, sizeof buf, "%ld Kio", (long)(mem >> 10));
    else snprintf(buf, sizeof buf, "%s", PLUS_TR("inconnue", "unknown"));
    ROW(PLUS_TR("Mémoire libre", "Free memory"), buf);
    snprintf(buf, sizeof buf, "%lu %s", (unsigned long)plus_save_file_size(),
        PLUS_TR("octets", "bytes"));
    ROW(PLUS_TR("Sauvegardes", "Saves"), buf);
#undef ROW

    y += 8;
    plus_gfx_hline(x, PLUS_SAFE_X + PLUS_SAFE_W - 9, y, t->border);
    y += 8;
    y += plus_ui_text_wrap(x, y, PLUS_SAFE_W - 16, t->fg,
        PLUS_TR("Sortie d'urgence : maintenir SHIFT et ALPHA, puis AC.",
                "Emergency exit: hold SHIFT and ALPHA, then press AC."));
    y += plus_ui_text_wrap(x, y, PLUS_SAFE_W - 16, t->fg,
        PLUS_TR("Démarrage sûr : maintenir DEL au lancement.",
                "Safe boot: hold DEL while starting."));
    plus_ui_text_wrap(x, y + 4, PLUS_SAFE_W - 16, t->muted,
        PLUS_TR("Logiciel libre (GPL-3.0). Interdit en examen.",
                "Free software (GPL-3.0). Not allowed in exams."));
    plus_ui_hint(PLUS_TR("BACK retour", "BACK back"));
}

lc_screen_t const screen_about = { .key = about_key, .draw = about_draw };

/* ===== Journal ===== */

static plus_ui_list_t logs_list;

static void logs_enter(void)
{
    plus_ui_list_init(&logs_list, plus_log_count(), 11);
    /* Aller à la fin : la ligne la plus récente. */
    logs_list.sel = logs_list.count > 0 ? logs_list.count - 1 : 0;
    logs_list.top = logs_list.count > logs_list.visible
        ? logs_list.count - logs_list.visible : 0;
}

static void logs_item(int i, char const **label, char const **value, void *ctx)
{
    (void)ctx;
    (void)value;
    *label = plus_log_line(i);
}

static void logs_key(plus_event_t const *ev)
{
    if(ev->key == PLUS_KEY_DEL && ev->type == PLUS_EV_DOWN) {
        plus_log_clear();
        logs_enter();
        return;
    }
    if(plus_ui_list_key(&logs_list, ev->key) == PLUS_UI_BACK) nav_pop();
}

static void logs_draw(void)
{
    plus_ui_clear();
    lc_bar(PLUS_TR("Journal", "Log"));
    plus_ui_list_draw(&logs_list, PLUS_SAFE_X + 2, PLUS_UI_TOP + 2,
        PLUS_SAFE_W - 4, logs_item, NULL);
    plus_ui_hint(PLUS_TR("DEL vider  BACK retour", "DEL clear  BACK back"));
}

lc_screen_t const screen_logs = {
    .enter = logs_enter, .key = logs_key, .draw = logs_draw,
};
