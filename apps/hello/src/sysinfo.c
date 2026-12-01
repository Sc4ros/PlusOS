// Hello Math+ : détection du modèle, de l'OS et de la mémoire.
//
// Aucune écriture : on lit seulement ce que gint a déjà déterminé.
// La version d'OS est lue au même endroit que gint (kernel.c, kinit) : c'est
// une zone en lecture seule de la ROM.
#include <gint/config.h>
#include <gint/display.h>
#include <gint/hardware.h>
#include <gint/kmalloc.h>
#include <string.h>
#include <stdint.h>
#include "hello.h"

/* Exportés par gint mais absents de ses en-têtes publics. */
extern uint32_t *gint_load_info;
#ifdef GINT_CG100_OS_COMPAT
int gint_cg100_get_CASIOWIN_API(void);
#endif

/* Versions d'OS internes testées par PlusOS (voir docs/RESEARCH.md §10). */
static char const *const tested_os[] = {
    "02.00.0000",
};

void sysinfo_read(struct sysinfo *si)
{
    memset(si, 0, sizeof *si);

    switch(gint[HWCALC]) {
    case HWCALC_FXCG100:
        si->model = "Graph Math+ / fx-CG100";
        si->is_cg100 = true;
        break;
    case HWCALC_FXCG50:
        si->model = "Graph 90+E / fx-CG50";
        break;
    case HWCALC_PRIZM:
        si->model = "Prizm fx-CG10/20";
        break;
    default:
        /* Textes à l'écran en ASCII : la police par défaut de gint n'a
           peut-être pas les accents (à vérifier en phase 3). */
        si->model = "Modele inconnu";
        break;
    }

    /* Même adresse que gint (P1, lecture seule). 10 caractères, pas de \0. */
    char const *version = (void *)0x80020020;
    memcpy(si->os_version, version, 10);
    si->os_version[10] = 0;
    for(int i = 0; i < 10; i++) {
        char c = si->os_version[i];
        if(!((c >= '0' && c <= '9') || c == '.')) si->os_version[i] = '?';
    }

#ifdef GINT_CG100_OS_COMPAT
    si->casiowin_api = gint_cg100_get_CASIOWIN_API();
#else
    si->casiowin_api = -1;
#endif

    for(unsigned i = 0; i < sizeof tested_os / sizeof *tested_os; i++) {
        if(si->is_cg100 && !strcmp(si->os_version, tested_os[i]))
            si->os_tested = true;
    }

    si->loaded_by_mpm = (gint_load_info != NULL);
}

int sysinfo_draw_ram(int x, int y)
{
    static char const *const names[] = { "_uram", "_ld1", "_ld2", "_ld3", "_ld4", "_os" };

    for(unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        kmalloc_arena_t *a = kmalloc_get_arena(names[i]);
        if(!a) continue;

        /* L'arène "_os" n'a pas d'adresses connues : on l'indique seulement. */
        if(!a->start || !a->end) {
            dprint(x, y, COL_FG, "%-6s tas de l'OS", names[i]);
        }
        else {
            uint32_t size = (uint32_t)a->end - (uint32_t)a->start;
            kmalloc_gint_stats_t *s = kmalloc_get_gint_stats(a);
            if(s)
                dprint(x, y, COL_FG, "%-6s %5d Kio, libre %5d Kio", names[i],
                    (int)(size >> 10), (int)(s->free_memory >> 10));
            else
                dprint(x, y, COL_FG, "%-6s %5d Kio", names[i], (int)(size >> 10));
        }
        y += 14;
    }
    return y;
}
