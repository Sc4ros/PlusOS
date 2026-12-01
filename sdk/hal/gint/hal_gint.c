// PlusSDK : HAL calculatrice (gint), pour Graph Math+ et Graph 90+E.
//
// - écran : on dessine directement dans la VRAM de gint (gint_vram), en
//   simple tampon pour que son contenu reste valable après dupdate() ;
// - clavier : événements gint traduits en PLUS_KEY_* ;
// - temps : RTC à 128 Hz (résolution d'environ 8 ms) ;
// - fichiers : chemins "/NOM" que gint envoie vers \\fls0 (stockage utilisateur).
//
// Aucune adresse mémoire en dur, aucune écriture hors du stockage utilisateur.
#include "../../src/hal.h"
#include <gint/clock.h>
#include <gint/cpu.h>
#include <gint/display.h>
#include <gint/hardware.h>
#include <gint/keyboard.h>
#include <gint/kmalloc.h>
#include <gint/rtc.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <string.h>

#if DWIDTH != PLUS_W || DHEIGHT != PLUS_H
#error "La taille d'écran de gint ne correspond pas à PLUS_W x PLUS_H"
#endif

static bool is_cg100 = false;
static plus_key_t translate(int key);

/* Code gint de chaque touche abstraite (0 si aucune), pour keydown(). */
static uint8_t key_codes[PLUS_KEY_COUNT];

bool hal_init(void)
{
    is_cg100 = (gint[HWCALC] == HWCALC_FXCG100);

    /* Simple tampon : dupdate() attend la fin du transfert et la VRAM garde
       l'image affichée, comme sur PC. Plus lent que le triple tampon de gint,
       mais le rendu est le même partout. */
    uint16_t *main_vram, *second_vram;
    dgetvram(&main_vram, &second_vram);
    dsetvram(main_vram, main_vram);

    /* Les codes gint tiennent sur un octet (rangée << 4 | colonne). */
    memset(key_codes, 0, sizeof key_codes);
    for(int code = 0xff; code > 0; code--) {
        plus_key_t k = translate(code);
        if(k != PLUS_KEY_NONE) key_codes[k] = (uint8_t)code;
    }

    /* Lit les appuis faits avant le lancement : keydown() reflète ensuite
       l'état réel du clavier (démarrage sûr). */
    clearevents();
    return true;
}

void hal_quit(void)
{
    clearevents();
}

plus_platform_t hal_platform(void) { return PLUS_PLATFORM_CALC; }

char const *hal_platform_name(void)
{
    switch(gint[HWCALC]) {
    case HWCALC_FXCG100: return "Graph Math+";
    case HWCALC_FXCG50:  return "Graph 90+E";
    default:             return "Casio (inconnu)";
    }
}

plus_color_t *hal_framebuffer(void)
{
    return gint_vram;
}

void hal_present(void)
{
    dupdate();
}

static plus_key_t translate(int key)
{
    switch(key) {
    case KEY_UP: return PLUS_KEY_UP;
    case KEY_DOWN: return PLUS_KEY_DOWN;
    case KEY_LEFT: return PLUS_KEY_LEFT;
    case KEY_RIGHT: return PLUS_KEY_RIGHT;
    case KEY_EXIT: return PLUS_KEY_BACK;      /* BACK sur Math+ */
    case KEY_MENU: return PLUS_KEY_HOME;      /* HOME sur Math+ */
    case KEY_OPTN: return PLUS_KEY_TOOLS;     /* TOOLS sur Math+ */
    case KEY_VARS: return PLUS_KEY_VARIABLE;
    case KEY_SHIFT: return PLUS_KEY_SHIFT;
    case KEY_ALPHA: return PLUS_KEY_ALPHA;
    case KEY_DEL: return PLUS_KEY_DEL;
    case KEY_ACON: return PLUS_KEY_AC;
    case KEY_EXE: return PLUS_KEY_EXE;
    case KEY_XOT: return PLUS_KEY_XOT;
    case KEY_FRAC: return PLUS_KEY_FRAC;
    case KEY_POWER: return PLUS_KEY_POWER;
    case KEY_SQUARE: return PLUS_KEY_SQUARE;
    case KEY_COMMA: return PLUS_KEY_COMMA;
    case KEY_SIN: return PLUS_KEY_SIN;
    case KEY_COS: return PLUS_KEY_COS;
    case KEY_TAN: return PLUS_KEY_TAN;
    case KEY_LEFTP: return PLUS_KEY_LEFTP;
    case KEY_RIGHTP: return PLUS_KEY_RIGHTP;
    case KEY_0: return PLUS_KEY_0;
    case KEY_1: return PLUS_KEY_1;
    case KEY_2: return PLUS_KEY_2;
    case KEY_3: return PLUS_KEY_3;
    case KEY_4: return PLUS_KEY_4;
    case KEY_5: return PLUS_KEY_5;
    case KEY_6: return PLUS_KEY_6;
    case KEY_7: return PLUS_KEY_7;
    case KEY_8: return PLUS_KEY_8;
    case KEY_9: return PLUS_KEY_9;
    case KEY_DOT: return PLUS_KEY_DOT;
    case KEY_EXP: return PLUS_KEY_EXP10;
    case KEY_NEG: return PLUS_KEY_NEG;
    case KEY_ADD: return PLUS_KEY_PLUS;
    case KEY_SUB: return PLUS_KEY_MINUS;
    case KEY_MUL: return PLUS_KEY_MUL;
    case KEY_DIV: return PLUS_KEY_DIV;
    /* Touches propres à la Graph Math+ */
    case KEY_OK: return PLUS_KEY_OK;
    case KEY_PREVTAB: return PLUS_KEY_TAB_PREV;
    case KEY_NEXTTAB: return PLUS_KEY_TAB_NEXT;
    case KEY_PAGEUP: return PLUS_KEY_PAGE_UP;
    case KEY_PAGEDOWN: return PLUS_KEY_PAGE_DOWN;
    case KEY_SETTINGS: return PLUS_KEY_SETTINGS;
    case KEY_CATALOG: return PLUS_KEY_CATALOG;
    case KEY_SQRT: return PLUS_KEY_SQRT;
    case KEY_EXPFUN: return PLUS_KEY_EXPFUN;
    default: break;
    }
    /* Graph 90+E : pas de touche OK ni TAB ; F1 sert de OK, F5/F6 de TAB. */
    if(!is_cg100) {
        if(key == KEY_F1) return PLUS_KEY_OK;
        if(key == KEY_F5) return PLUS_KEY_TAB_PREV;
        if(key == KEY_F6) return PLUS_KEY_TAB_NEXT;
    }
    return PLUS_KEY_NONE;
}

bool hal_poll_key(struct hal_key_event *ev)
{
    while(1) {
        key_event_t e = pollevent();
        if(e.type == KEYEV_NONE) return false;
        if(e.type != KEYEV_DOWN && e.type != KEYEV_UP) continue;
        plus_key_t k = translate(e.key);
        if(k == PLUS_KEY_NONE) continue;
        ev->key = k;
        ev->down = (e.type == KEYEV_DOWN);
        return true;
    }
}

void hal_idle(void)
{
    /* Dort jusqu'à la prochaine interruption (balayage du clavier, RTC...). */
    sleep();
}

bool hal_quit_requested(void)
{
    /* Sur la calculatrice, c'est le programme qui décide (touche HOME). */
    return false;
}

/* rtc_ticks() repart de zéro à minuit : on ajoute un jour à chaque retour. */
static uint32_t last_ticks = 0;
static uint64_t day_offset = 0;

uint32_t hal_time_ms(void)
{
    uint32_t t = rtc_ticks();
    if(t < last_ticks) day_offset += 24ull * 3600ull * 128ull;
    last_ticks = t;
    return (uint32_t)(((uint64_t)t + day_offset) * 1000ull / 128ull);
}

void hal_sleep_ms(uint32_t ms)
{
    if(ms) sleep_ms(ms);
}

bool hal_fs_path(char const *name, char *out, size_t out_size)
{
    int n = snprintf(out, out_size, "/%s", name);
    return n > 0 && (size_t)n < out_size;
}

bool hal_key_held(plus_key_t key)
{
    int k = (int)key;
    if(k <= 0 || k >= PLUS_KEY_COUNT || !key_codes[k]) return false;
    return keydown(key_codes[k]) != 0;
}

void hal_emergency_exit(void)
{
    /* exit() de fxlibc appelle _Exit() de gint, qui revient au code de
       démarrage par longjmp : même chemin qu'un retour de main(), donc retour
       propre à MPM et au menu Casio. Rien n'est écrit. */
    hal_quit();
    exit(0);
}

bool hal_clock(int *hours, int *minutes)
{
    rtc_time_t t;
    rtc_get_time(&t);
    *hours = t.hours;
    *minutes = t.minutes;
    return true;
}

int32_t hal_mem_free(void)
{
    /* Arènes de gint : RAM utilisateur et bloc annoncé par MPM. */
    static char const *const names[] = { "_uram", "_ld1" };
    int32_t total = 0;
    bool found = false;
    for(unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        kmalloc_arena_t *a = kmalloc_get_arena(names[i]);
        if(!a) continue;
        kmalloc_gint_stats_t *s = kmalloc_get_gint_stats(a);
        if(!s) continue;
        total += (int32_t)s->free_memory;
        found = true;
    }
    return found ? total : -1;
}

char const *hal_os_version(void)
{
    /* Même adresse que gint (kernel.c) : zone ROM en lecture seule,
       10 caractères sans octet nul final. */
    static char version[11];
    if(!version[0]) {
        char const *rom = (void *)0x80020020;
        memcpy(version, rom, 10);
        version[10] = 0;
        for(int i = 0; i < 10; i++) {
            char c = version[i];
            if(!((c >= '0' && c <= '9') || c == '.')) version[i] = '?';
        }
    }
    return version;
}

bool hal_fs_list(void (*cb)(char const *name, long size, bool dir, void *ctx), void *ctx)
{
    /* Appelée dans plus_fs_batch() : on est dans le monde de l'OS, gint
       peut utiliser BFile (opendir/readdir/stat de src/fs/fugue). */
    DIR *d = opendir("/");
    if(!d) return false;
    struct dirent *e;
    while((e = readdir(d))) {
        bool dir = (e->d_type == DT_DIR);
        long size = -1;
        if(!dir) {
            char path[300];
            struct stat st;
            snprintf(path, sizeof path, "/%s", e->d_name);
            if(stat(path, &st) == 0) size = (long)st.st_size;
        }
        cb(e->d_name, size, dir, ctx);
    }
    closedir(d);
    return true;
}
