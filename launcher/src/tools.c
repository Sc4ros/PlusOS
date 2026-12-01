// Lanceur PlusOS : outils (chronomètre, minuteur, convertisseur, fichiers).
#include "lc.h"
#include <stdio.h>
#include <string.h>

/* Grand affichage d'une durée : « 12:34.56 » (centièmes) ou « 12:34 ». */
static void big_time(int cx, int y, uint32_t ms, bool cents, plus_color_t c)
{
    char buf[24];
    uint32_t s = ms / 1000;
    if(cents)
        snprintf(buf, sizeof buf, "%02lu:%02lu.%02lu", (unsigned long)(s / 60),
            (unsigned long)(s % 60), (unsigned long)(ms % 1000 / 10));
    else
        snprintf(buf, sizeof buf, "%02lu:%02lu", (unsigned long)(s / 60),
            (unsigned long)(s % 60));
    struct plus_text_style st = { c, PLUS_NONE, PLUS_ALIGN_CENTER, 3 };
    plus_text_ex(cx, y, &st, buf);
}

/* Carte arrondie au centre de l'écran, sous la barre du haut. */
static void card(int y, int h)
{
    plus_theme_t const *t = plus_ui_theme();
    int x = PLUS_SAFE_X + 20, w = PLUS_SAFE_W - 40;
    plus_gfx_fill_round_rect(x + 2, y + 3, w, h, 10, plus_color_mix(t->bg, PLUS_BLACK, 50));
    plus_gfx_fill_round_rect(x, y, w, h, 10, t->panel);
}

/* ===== Chronomètre =====
   OK : départ / arrêt. EXE : tour (en marche) ou remise à zéro (arrêté).
   Il continue de tourner quand on quitte l'écran. */

#define LAPS 6

static struct {
    bool running;
    uint32_t start, acc;              /* acc : temps cumulé avant le départ */
    uint32_t laps[LAPS];
    int nlaps;
} chrono;

uint32_t chrono_elapsed(void)
{
    return chrono.acc + (chrono.running ? plus_time_ms() - chrono.start : 0);
}

static void chrono_key(plus_event_t const *ev)
{
    if(ev->type != PLUS_EV_DOWN) return;
    switch(ev->key) {
    case PLUS_KEY_OK:
        if(chrono.running) { chrono.acc = chrono_elapsed(); chrono.running = false; }
        else { chrono.start = plus_time_ms(); chrono.running = true; }
        break;
    case PLUS_KEY_EXE:
        if(chrono.running) {
            if(chrono.nlaps == LAPS) {
                memmove(chrono.laps, chrono.laps + 1, (LAPS - 1) * sizeof *chrono.laps);
                chrono.nlaps--;
            }
            chrono.laps[chrono.nlaps++] = chrono_elapsed();
        }
        else {
            memset(&chrono, 0, sizeof chrono);
        }
        break;
    case PLUS_KEY_BACK: nav_pop(); break;
    default: break;
    }
}

static bool chrono_tick(uint32_t now)
{
    (void)now;
    return chrono.running;
}

static void chrono_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_gfx_gradient_v(0, PLUS_UI_BAR_H, PLUS_W, PLUS_H - PLUS_UI_BAR_H, t->bg,
        plus_color_mix(t->bg, t->accent, 40));
    lc_bar(PLUS_TR("Chronomètre", "Stopwatch"));
    card(PLUS_UI_BAR_H + 10, 70);
    big_time(PLUS_W / 2, PLUS_UI_BAR_H + 26, chrono_elapsed(), true,
        chrono.running ? t->accent : t->fg);
    struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(PLUS_W / 2, PLUS_UI_BAR_H + 62, &st,
        chrono.running ? PLUS_TR("En marche", "Running")
                       : (chrono_elapsed() ? PLUS_TR("Arrêté", "Stopped")
                                           : PLUS_TR("Prêt", "Ready")));

    int y = PLUS_UI_BAR_H + 92;
    for(int i = chrono.nlaps - 1; i >= 0; i--) {
        uint32_t lap = chrono.laps[i] - (i ? chrono.laps[i - 1] : 0);
        uint32_t tot = chrono.laps[i];
        plus_textf(PLUS_SAFE_X + 40, y, t->fg, PLUS_TR("Tour %d", "Lap %d"), i + 1);
        plus_textf(PLUS_SAFE_X + 140, y, t->accent, "+%lu.%02lu s",
            (unsigned long)(lap / 1000), (unsigned long)(lap % 1000 / 10));
        plus_textf(PLUS_SAFE_X + 250, y, t->muted, "%02lu:%02lu.%02lu",
            (unsigned long)(tot / 60000), (unsigned long)(tot / 1000 % 60),
            (unsigned long)(tot % 1000 / 10));
        y += 14;
    }
    plus_ui_hint(chrono.running
        ? PLUS_TR("OK arrêter  EXE tour  BACK retour", "OK stop  EXE lap  BACK back")
        : PLUS_TR("OK démarrer  EXE remettre à zéro  BACK retour",
                  "OK start  EXE reset  BACK back"));
}

lc_screen_t const screen_chrono = {
    .key = chrono_key, .draw = chrono_draw, .tick = chrono_tick,
};

/* ===== Minuteur =====
   Chiffres : durée (comme un four, les chiffres entrent par la droite).
   ↑ ↓ : ± 1 minute. OK : départ / pause. EXE : remise à zéro. */

static struct {
    uint32_t set_ms;                  /* durée réglée */
    uint32_t left_ms;                 /* restant à la dernière pause */
    uint32_t start;
    bool running, done;
    int digits;                       /* saisie : mmss */
} timer;

static uint32_t timer_left(void)
{
    if(!timer.running) return timer.left_ms;
    uint32_t spent = plus_time_ms() - timer.start;
    return spent >= timer.left_ms ? 0 : timer.left_ms - spent;
}

static void timer_set_from_digits(void)
{
    int mm = timer.digits / 100, ss = timer.digits % 100;
    timer.set_ms = timer.left_ms = (uint32_t)(mm * 60 + ss) * 1000;
    timer.done = false;
}

static void timer_key(plus_event_t const *ev)
{
    plus_key_t k = ev->key;
    if(k == PLUS_KEY_BACK) { if(ev->type == PLUS_EV_DOWN) nav_pop(); return; }
    if(timer.done && ev->type == PLUS_EV_DOWN) {
        /* Fin : n'importe quelle touche arrête l'alerte. */
        timer.done = false;
        timer.left_ms = timer.set_ms;
        return;
    }
    if(k == PLUS_KEY_OK && ev->type == PLUS_EV_DOWN) {
        if(timer.running) { timer.left_ms = timer_left(); timer.running = false; }
        else if(timer.left_ms > 0) { timer.start = plus_time_ms(); timer.running = true; }
        return;
    }
    if(timer.running) return;
    if(k >= PLUS_KEY_0 && k <= PLUS_KEY_9 && ev->type == PLUS_EV_DOWN) {
        timer.digits = (timer.digits * 10 + (int)(k - PLUS_KEY_0)) % 10000;
        timer_set_from_digits();
    }
    else if(k == PLUS_KEY_DEL && ev->type == PLUS_EV_DOWN) {
        timer.digits /= 10;
        timer_set_from_digits();
    }
    else if(k == PLUS_KEY_UP || k == PLUS_KEY_DOWN) {
        int total = (int)(timer.left_ms / 1000) + (k == PLUS_KEY_UP ? 60 : -60);
        if(total < 0) total = 0;
        if(total > 99 * 60 + 59) total = 99 * 60 + 59;
        timer.digits = (total / 60) * 100 + total % 60;
        timer.set_ms = timer.left_ms = (uint32_t)total * 1000;
    }
    else if(k == PLUS_KEY_EXE && ev->type == PLUS_EV_DOWN) {
        timer.left_ms = timer.set_ms;
    }
}

static bool timer_tick(uint32_t now)
{
    (void)now;
    if(timer.running && timer_left() == 0) {
        timer.running = false;
        timer.left_ms = 0;
        timer.done = true;
        return true;
    }
    if(timer.done) return true;   /* l'écran clignote */
    return timer.running;
}

static void timer_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    bool flash = timer.done && (plus_time_ms() / 300) % 2 == 0;
    plus_color_t bg = flash ? t->accent : t->bg;
    plus_gfx_gradient_v(0, PLUS_UI_BAR_H, PLUS_W, PLUS_H - PLUS_UI_BAR_H, bg,
        plus_color_mix(bg, t->accent, 40));
    lc_bar(PLUS_TR("Minuteur", "Timer"));
    card(PLUS_UI_BAR_H + 10, 92);
    big_time(PLUS_W / 2, PLUS_UI_BAR_H + 26, timer_left(), false,
        timer.done ? t->danger : (timer.running ? t->accent : t->fg));

    /* Barre de progression */
    int bw = PLUS_SAFE_W - 100, bx = (PLUS_W - bw) / 2, by = PLUS_UI_BAR_H + 66;
    plus_gfx_fill_round_rect(bx, by, bw, 8, 4, plus_color_mix(t->panel, t->border, 150));
    if(timer.set_ms > 0) {
        int fw = (int)((uint64_t)bw * timer_left() / timer.set_ms);
        if(fw > 0) plus_gfx_fill_round_rect(bx, by, fw, 8, 4, t->accent);
    }
    struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(PLUS_W / 2, PLUS_UI_BAR_H + 82, &st,
        timer.done ? PLUS_TR("Temps écoulé !", "Time's up!")
                   : timer.running ? PLUS_TR("En cours", "Running")
                                   : PLUS_TR("Tape la durée : 1 0 3 0 = 10:30",
                                             "Type the time: 1 0 3 0 = 10:30"));
    plus_ui_hint(timer.running
        ? PLUS_TR("OK pause  BACK retour", "OK pause  BACK back")
        : PLUS_TR("Chiffres durée  ↑↓ minute  OK départ  EXE rétablir",
                  "Digits time  ↑↓ minute  OK start  EXE reset"));
}

lc_screen_t const screen_timer = {
    .key = timer_key, .draw = timer_draw, .tick = timer_tick,
};

/* ===== Convertisseur d'unités =====
   ↑ ↓ : ligne (catégorie, de, vers). ← → : changer. Chiffres, « . » et (-) :
   valeur ; DEL efface. */

struct unit { char const *name; double factor, offset; };
/* valeur dans l'unité de base = valeur * factor + offset */

static struct unit const u_len[] = {
    { "mm", 0.001, 0 }, { "cm", 0.01, 0 }, { "m", 1, 0 }, { "km", 1000, 0 },
    { "pouce", 0.0254, 0 }, { "pied", 0.3048, 0 }, { "mile", 1609.344, 0 },
};
static struct unit const u_mass[] = {
    { "mg", 1e-6, 0 }, { "g", 0.001, 0 }, { "kg", 1, 0 }, { "t", 1000, 0 },
    { "livre", 0.45359237, 0 }, { "once", 0.028349523125, 0 },
};
static struct unit const u_temp[] = {
    { "°C", 1, 273.15 }, { "K", 1, 0 }, { "°F", 5.0 / 9.0, 273.15 - 32 * 5.0 / 9.0 },
};
static struct unit const u_speed[] = {
    { "m/s", 1, 0 }, { "km/h", 1 / 3.6, 0 }, { "mph", 0.44704, 0 }, { "noeud", 1852.0 / 3600, 0 },
};
static struct unit const u_time[] = {
    { "s", 1, 0 }, { "min", 60, 0 }, { "h", 3600, 0 }, { "jour", 86400, 0 },
    { "semaine", 604800, 0 },
};
static struct unit const u_data[] = {
    { "octet", 1, 0 }, { "Kio", 1024, 0 }, { "Mio", 1048576, 0 }, { "Gio", 1073741824.0, 0 },
    { "bit", 0.125, 0 },
};
static struct unit const u_energy[] = {
    { "J", 1, 0 }, { "kJ", 1000, 0 }, { "Wh", 3600, 0 }, { "kWh", 3.6e6, 0 },
    { "cal", 4.184, 0 }, { "kcal", 4184, 0 }, { "eV", 1.602176634e-19, 0 },
};

static struct {
    char const *fr, *en;
    struct unit const *units;
    int count;
} const categories[] = {
    { "Longueur", "Length", u_len, 7 },
    { "Masse", "Mass", u_mass, 6 },
    { "Température", "Temperature", u_temp, 3 },
    { "Vitesse", "Speed", u_speed, 4 },
    { "Durée", "Time", u_time, 5 },
    { "Données", "Data", u_data, 5 },
    { "Énergie", "Energy", u_energy, 7 },
};
#define NCAT ((int)(sizeof categories / sizeof *categories))

static struct {
    int row, cat, from, to;
    char input[16];
} conv = { 0, 0, 3, 2, "1" };

double conv_value(int cat, int from, int to, double v)
{
    struct unit const *a = &categories[cat].units[from], *b = &categories[cat].units[to];
    double base = v * a->factor + a->offset;
    return (base - b->offset) / b->factor;
}

static double parse_input(void)
{
    double v = 0, scale = 0;
    bool neg = false;
    for(char const *p = conv.input; *p; p++) {
        if(*p == '-') neg = true;
        else if(*p == '.') scale = 1;
        else {
            v = v * 10 + (*p - '0');
            if(scale) scale *= 10;
        }
    }
    if(scale) v /= scale;
    return neg ? -v : v;
}

/* Nombre lisible avec 6 chiffres significatifs, sans dépendre de %g. */
void conv_format(double v, char *buf, size_t size)
{
    if(v != v) { snprintf(buf, size, "?"); return; }
    bool neg = v < 0;
    if(neg) v = -v;
    int exp10 = 0;
    /* Très grand ou très petit : notation scientifique, mantisse dans [1, 10). */
    if(v != 0 && (v >= 1e6 || v < 1e-3)) {
        while(v >= 10) { v /= 10; exp10++; }
        while(v < 1) { v *= 10; exp10--; }
    }
    /* Arrondi à 6 chiffres significatifs */
    long ip = (long)v;
    int int_digits = 1;
    for(long t = ip; t >= 10; t /= 10) int_digits++;
    int decimals = 6 - int_digits;
    if(decimals < 0) decimals = 0;
    long mult = 1;
    for(int i = 0; i < decimals; i++) mult *= 10;
    long scaled = (long)(v * (double)mult + 0.5);
    ip = scaled / mult;
    long frac = scaled % mult;
    char fbuf[32] = "";   /* assez pour un long sur 64 bits (GCC le vérifie) */
    if(decimals > 0 && frac) {
        snprintf(fbuf, sizeof fbuf, ".%0*ld", decimals, frac);
        size_t n = strlen(fbuf);
        while(n > 1 && fbuf[n - 1] == '0') fbuf[--n] = 0;
    }
    if(exp10 == 0)
        snprintf(buf, size, "%s%ld%s", neg ? "-" : "", ip, fbuf);
    else
        snprintf(buf, size, "%s%ld%s × 10^%d", neg ? "-" : "", ip, fbuf, exp10);
}

static void conv_key(plus_event_t const *ev)
{
    plus_key_t k = ev->key;
    int n = categories[conv.cat].count;
    switch(k) {
    case PLUS_KEY_BACK: if(ev->type == PLUS_EV_DOWN) nav_pop(); return;
    case PLUS_KEY_UP: conv.row = (conv.row + 2) % 3; return;
    case PLUS_KEY_DOWN: conv.row = (conv.row + 1) % 3; return;
    case PLUS_KEY_LEFT: case PLUS_KEY_RIGHT: {
        int d = (k == PLUS_KEY_RIGHT) ? 1 : -1;
        if(conv.row == 0) {
            conv.cat = (conv.cat + d + NCAT) % NCAT;
            conv.from = 0;
            conv.to = categories[conv.cat].count > 1 ? 1 : 0;
        }
        else if(conv.row == 1) conv.from = (conv.from + d + n) % n;
        else conv.to = (conv.to + d + n) % n;
        return;
    }
    case PLUS_KEY_OK: case PLUS_KEY_EXE: {
        /* Inverse les deux unités */
        int t = conv.from; conv.from = conv.to; conv.to = t;
        return;
    }
    default: break;
    }
    if(ev->type != PLUS_EV_DOWN && k != PLUS_KEY_DEL) return;
    size_t len = strlen(conv.input);
    if(k >= PLUS_KEY_0 && k <= PLUS_KEY_9 && len < 12) {
        if(!strcmp(conv.input, "0")) len = 0;
        conv.input[len] = (char)('0' + (k - PLUS_KEY_0));
        conv.input[len + 1] = 0;
    }
    else if(k == PLUS_KEY_DOT && !strchr(conv.input, '.') && len < 12) {
        strcat(conv.input, len ? "." : "0.");
    }
    else if((k == PLUS_KEY_NEG || k == PLUS_KEY_MINUS) && ev->type == PLUS_EV_DOWN) {
        if(conv.input[0] == '-') memmove(conv.input, conv.input + 1, len);
        else if(len < 12) { memmove(conv.input + 1, conv.input, len + 1); conv.input[0] = '-'; }
    }
    else if(k == PLUS_KEY_DEL || k == PLUS_KEY_AC) {
        if(k == PLUS_KEY_AC || len <= 1) strcpy(conv.input, "0");
        else conv.input[len - 1] = 0;
    }
}

static void conv_row(int y, int row, char const *label, char const *value)
{
    plus_theme_t const *t = plus_ui_theme();
    int x = PLUS_SAFE_X + 30, w = PLUS_SAFE_W - 60;
    bool on = conv.row == row;
    plus_gfx_fill_round_rect(x, y, w, 24, 8, on ? t->panel_sel : t->panel);
    if(on) plus_gfx_round_rect(x, y, w, 24, 8, t->accent);
    plus_text(x + 12, y + 8, t->muted, label);
    struct plus_text_style st = { on ? t->accent : t->fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(x + w / 2 + 30, y + 8, &st, value);
    if(on) {
        plus_text(x + 110, y + 8, t->accent, "←");
        plus_text(x + w - 18, y + 8, t->accent, "→");
    }
}

static void conv_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Convertisseur", "Converter"));
    struct unit const *u = categories[conv.cat].units;

    conv_row(PLUS_UI_TOP + 6, 0, PLUS_TR("Grandeur", "Quantity"),
        PLUS_TR(categories[conv.cat].fr, categories[conv.cat].en));
    conv_row(PLUS_UI_TOP + 36, 1, PLUS_TR("De", "From"), u[conv.from].name);
    conv_row(PLUS_UI_TOP + 66, 2, PLUS_TR("Vers", "To"), u[conv.to].name);

    /* Résultat */
    char out[48], line[96];
    conv_format(conv_value(conv.cat, conv.from, conv.to, parse_input()), out, sizeof out);
    int y = PLUS_UI_TOP + 104;
    card(y - 4, 70);
    snprintf(line, sizeof line, "%s %s =", conv.input, u[conv.from].name);
    struct plus_text_style st = { t->muted, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(PLUS_W / 2, y + 6, &st, line);
    snprintf(line, sizeof line, "%s %s", out, u[conv.to].name);
    st.fg = t->accent;
    st.scale = plus_utf8_length(line) <= 20 ? 2 : 1;
    plus_text_ex(PLUS_W / 2, y + 26, &st, line);
    plus_ui_hint(PLUS_TR("Chiffres valeur  ↑↓ ligne  ← → choix  OK inverser",
                         "Digits value  ↑↓ row  ← → choose  OK swap"));
}

lc_screen_t const screen_convert = { .key = conv_key, .draw = conv_draw };

/* ===== Fichiers =====
   Liste de la racine du stockage. DEL : supprimer (avec confirmation). */

#define FILES_MAX 64

static plus_fs_entry_t files[FILES_MAX];
static int nfiles;
static plus_ui_list_t files_list;
static char files_target[32];

static void files_refresh(void)
{
    nfiles = plus_fs_list(files, FILES_MAX);
    int sel = files_list.sel;
    plus_ui_list_init(&files_list, nfiles > 0 ? nfiles : 0, 10);
    if(sel >= files_list.count) sel = files_list.count - 1;
    if(sel < 0) sel = 0;
    files_list.sel = sel;
    files_list.top = sel >= files_list.visible ? sel - files_list.visible + 1 : 0;
}

static void files_enter(void)
{
    files_list.sel = 0;
    files_refresh();
}

static void files_item(int i, char const **label, char const **value, void *ctx)
{
    static char sizes[2][24];
    (void)ctx;
    *label = files[i].name;
    char *b = sizes[i & 1];
    if(files[i].dir) snprintf(b, sizeof sizes[0], "%s", PLUS_TR("dossier", "folder"));
    else if(files[i].size < 0) snprintf(b, sizeof sizes[0], "?");
    else if(files[i].size < 10240) snprintf(b, sizeof sizes[0], "%ld o", files[i].size);
    else snprintf(b, sizeof sizes[0], "%ld Kio", files[i].size / 1024);
    *value = b;
}

static void files_do_delete(void)
{
    bool ok = plus_fs_remove(files_target);
    plus_log("Suppression de %s : %s", files_target, ok ? "ok" : "échec");
    files_refresh();
    if(!ok) lc_message(PLUS_TR("Erreur", "Error"),
        PLUS_TR("Le fichier n'a pas pu être supprimé.", "The file could not be deleted."));
}

static void files_key(plus_event_t const *ev)
{
    plus_ui_action_t a = plus_ui_list_key(&files_list, ev->key);
    if(a == PLUS_UI_BACK) { nav_pop(); return; }
    if(ev->type != PLUS_EV_DOWN || nfiles <= 0) return;
    if(ev->key == PLUS_KEY_DEL) {
        plus_fs_entry_t const *f = &files[files_list.sel];
        if(f->dir) {
            lc_message(PLUS_TR("Dossier", "Folder"),
                PLUS_TR("PlusOS ne supprime pas les dossiers.", "PlusOS does not delete folders."));
            return;
        }
        snprintf(files_target, sizeof files_target, "%s", f->name);
        static char text[120];
        snprintf(text, sizeof text,
            PLUS_TR("Supprimer « %s » ? C'est définitif.", "Delete \"%s\"? This cannot be undone."),
            f->name);
        lc_confirm(PLUS_TR("Supprimer", "Delete"), text, files_do_delete);
    }
}

static void files_draw(void)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_ui_clear();
    lc_bar(PLUS_TR("Fichiers", "Files"));
    if(nfiles < 0) {
        plus_ui_text_wrap(PLUS_SAFE_X + 10, PLUS_UI_TOP + 10, PLUS_SAFE_W - 20, t->danger,
            PLUS_TR("Impossible de lire la liste des fichiers.", "Cannot read the file list."));
    }
    else if(nfiles == 0) {
        plus_text(PLUS_SAFE_X + 10, PLUS_UI_TOP + 10, t->muted, PLUS_TR("Aucun fichier.", "No files."));
    }
    else {
        long total = 0;
        for(int i = 0; i < nfiles; i++) if(files[i].size > 0) total += files[i].size;
        plus_textf(PLUS_SAFE_X + 8, PLUS_UI_TOP + 2, t->muted,
            PLUS_TR("%d éléments, %ld Kio au total", "%d items, %ld KiB in total"),
            nfiles, total / 1024);
        plus_ui_list_draw(&files_list, PLUS_SAFE_X + 4, PLUS_UI_TOP + 16, PLUS_SAFE_W - 8,
            files_item, NULL);
    }
    plus_ui_hint(PLUS_TR("DEL supprimer (avec confirmation)  BACK retour",
                         "DEL delete (asks first)  BACK back"));
}

lc_screen_t const screen_files = {
    .enter = files_enter, .key = files_key, .draw = files_draw,
};

void tools_reset(void)
{
    memset(&chrono, 0, sizeof chrono);
    memset(&timer, 0, sizeof timer);
    conv.row = 0;
    conv.cat = 0;
    conv.from = 3;
    conv.to = 2;
    strcpy(conv.input, "1");
}
