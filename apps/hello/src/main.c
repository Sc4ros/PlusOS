// Hello Math+ : premier add-in PlusOS (phase 2).
//
// Objectif : vérifier sur la vraie calculatrice que la chaîne de compilation
// marche, que le texte s'affiche, que le clavier est lu, et relever les codes
// de touche réels (KEYS.TXT -> docs/KEYS.md).
//
// Sécurité : aucune écriture en dehors de /KEYS.TXT (et seulement après
// confirmation), pas d'overclock, pas d'adresse mémoire écrite en dur.
// Quitter = sortir de main() : gint rend la main à MPM proprement.
// (Sur CG100, gint ne sait pas ouvrir le menu Casio puis revenir : RESEARCH.md C3.)
#include <gint/display.h>
#include <gint/keyboard.h>
#include "hello.h"

void ui_header(char const *title)
{
    drect(0, 0, DWIDTH - 1, 23, COL_ACCENT);
    dtext_opt(8, 12, C_WHITE, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, title, -1);
    dtext_opt(DWIDTH - 8, 12, C_WHITE, C_NONE, DTEXT_RIGHT, DTEXT_MIDDLE,
        "PlusOS " PLUSOS_VERSION, -1);
}

void ui_footer(char const *hint)
{
    drect(0, DHEIGHT - 20, DWIDTH - 1, DHEIGHT - 1, 0xe71c);
    dtext_opt(8, DHEIGHT - 10, COL_FG, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, hint, -1);
}

static void draw_home(struct sysinfo const *si)
{
    dclear(COL_BG);
    ui_header("Hello Math+");

    int y = 32;
    dprint(8, y, COL_FG, "Modele : %s", si->model);              y += 16;
    dprint(8, y, COL_FG, "OS interne : %s (API gint %d)",
        si->os_version, si->casiowin_api);                         y += 16;
    if(si->os_tested)
        dtext(8, y, COL_OK, "OS teste par PlusOS.");
    else
        dtext(8, y, COL_WARN, "OS NON teste : resultats a confirmer.");
    y += 16;
    dprint(8, y, COL_FG, "Lance par MPM : %s", si->loaded_by_mpm ? "oui" : "non");
    y += 16;
    dprint(8, y, COL_FG, "Ecran gint : %d x %d", DWIDTH, DHEIGHT);
    y += 20;
    dtext(8, y, COL_MUTED, "Memoire (arenes gint) :");      y += 14;
    y = sysinfo_draw_ram(16, y);

    /* Repères d'écran : cadre de la zone gint et de la zone sûre 384x216. */
    drect_border(0, 0, DWIDTH - 1, DHEIGHT - 1, C_NONE, 1, COL_WARN);
    int sx = (DWIDTH - 384) / 2, sy = (DHEIGHT - 216) / 2;
    drect_border(sx, sy, sx + 383, sy + 215, C_NONE, 1, COL_MUTED);

    ui_footer("OK: test guide  EXE: test libre  BACK: quitter");
    dupdate();
}

int main(void)
{
    struct sysinfo si;
    sysinfo_read(&si);

    while(1) {
        draw_home(&si);

        /* Pas de GETKEY_MENU : HOME ne mène nulle part sur CG100. On gère
           BACK et HOME nous-mêmes pour quitter. */
        key_event_t ev = getkey_opt(GETKEY_REP_ARROWS, NULL);
        switch(ev.key) {
        case KEY_OK:
        case KEY_F1:    /* Graph 90+E : pas de touche OK */
            keytest_guided(&si);
            break;
        case KEY_EXE:
            keytest_free(&si);
            break;
        case KEY_BACK:
        case KEY_HOME:
            return 0;
        default:
            break;
        }
    }
}
