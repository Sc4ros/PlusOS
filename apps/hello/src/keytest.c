// Hello Math+ : écrans de test du clavier.
//
// Test guidé : l'écran demande chaque touche imprimée sur la Graph Math+, dans
// l'ordre du clavier. Si une touche ne répond pas (ou n'existe pas), on attend
// 10 s et elle est notée « non vue ». À la fin, on peut écrire KEYS.TXT à la
// racine du stockage ; tools/keys_to_md.py le transforme en docs/KEYS.md.
//
// Test libre : affiche le code gint, la rangée et la colonne de chaque appui.
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/timer.h>
#include <gint/defs/call.h>
#include <gint/gint.h>
#include <stdio.h>
#include <string.h>
#include "hello.h"

/* Libellés imprimés sur le clavier, de haut en bas et de gauche à droite.
   L'ordre suit la matrice CG100 de gint (src/keysc/keydev.c) ; c'est une
   hypothèse que ce test sert justement à vérifier. */
static char const *const labels[] = {
    "ON", "HOME", "TAB <", "FLECHE HAUT", "TAB >", "PAGE HAUT",
    "SETTINGS", "BACK", "FLECHE GAUCHE", "OK", "FLECHE DROITE", "PAGE BAS",
    "SHIFT", "ALPHA", "VARIABLE", "FLECHE BAS", "CATALOG", "TOOLS (...)",
    "X,O,T", "FRACTION", "RACINE", "PUISSANCE ^", "CARRE x2", "e^x",
    "VIRGULE ,", "sin", "cos", "tan", "(", ")",
    "7", "8", "9", "DEL", "AC",
    "4", "5", "6", "MULTIPLIER", "DIVISER",
    "1", "2", "3", "PLUS", "MOINS",
    "0", "POINT .", "x10^x", "(-)", "EXE",
};
#define NLABELS ((int)(sizeof labels / sizeof *labels))

struct result {
    bool seen;
    unsigned char key, row, col;
};
static struct result results[NLABELS];

#define TIMEOUT_US 10000000   /* 10 s sans appui = touche passée */

/* Attend un appui (KEYEV_DOWN) pendant au plus TIMEOUT_US.
   Retourne un événement de type KEYEV_NONE en cas de délai dépassé. */
static key_event_t wait_press(void)
{
    volatile int timeout = 0;
    /* GINT_CALL_SET() attend un int * : le cast retire seulement volatile. */
    int t = timer_configure(TIMER_ANY, TIMEOUT_US, GINT_CALL_SET((int *)&timeout));
    if(t >= 0) timer_start(t);

    key_event_t ev;
    do {
        ev = waitevent(t >= 0 ? &timeout : NULL);
    } while(ev.type != KEYEV_DOWN && ev.type != KEYEV_NONE);

    if(t >= 0) timer_stop(t);
    return ev;
}

static void draw_step(struct sysinfo const *si, int i, int prev)
{
    dclear(COL_BG);
    ui_header("Test clavier guide");
    dprint(8, 36, COL_MUTED, "Touche %d / %d", i + 1, NLABELS);
    dtext(8, 60, COL_FG, "Appuie sur :");
    dtext_opt(DWIDTH / 2, 92, COL_ACCENT, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE,
        labels[i], -1);
    dtext(8, 124, COL_MUTED, "Rien pendant 10 s = touche passee.");

    if(prev >= 0) {
        struct result const *r = &results[prev];
        if(r->seen)
            dprint(8, 150, COL_OK, "%s -> %s (0x%02x) rang %d col %d",
                labels[prev], key_name(r->key, si->is_cg100), r->key, r->row, r->col);
        else
            dprint(8, 150, COL_WARN, "%s -> non vue", labels[prev]);
    }
    ui_footer("Une touche = un appui, dans l'ordre");
    dupdate();
}

/* Exécutée dans le monde de l'OS (gint_world_switch) : gint ne passe pas
   lui-même dans ce monde pour les fichiers (voir <gint/bfile.h>). */
static int write_keys_txt_os(void *arg)
{
    struct sysinfo const *si = arg;
    /* gint traduit "/KEYS.TXT" en \\fls0\KEYS.TXT (src/fs/fugue). On ne
       touche qu'à ce fichier, à la racine du stockage utilisateur. */
    FILE *fp = fopen("/KEYS.TXT", "w");
    if(!fp) return 0;

    fprintf(fp, "# PlusOS Hello Math+ %s - test clavier\n", PLUSOS_VERSION);
    fprintf(fp, "# model=%s\n# os=%s\n# api=%d\n", si->model, si->os_version,
        si->casiowin_api);
    fprintf(fp, "# label;seen;key_hex;key_name;row;col\n");
    for(int i = 0; i < NLABELS; i++) {
        struct result const *r = &results[i];
        if(r->seen)
            fprintf(fp, "%s;1;0x%02x;%s;%d;%d\n", labels[i], r->key,
                key_name(r->key, si->is_cg100), r->row, r->col);
        else
            fprintf(fp, "%s;0;;;;\n", labels[i]);
    }
    int rc = fclose(fp);
    return rc == 0;
}

static bool write_keys_txt(struct sysinfo const *si)
{
    return gint_world_switch(GINT_CALL(write_keys_txt_os, (void *)si)) != 0;
}

void keytest_guided(struct sysinfo const *si)
{
    memset(results, 0, sizeof results);
    clearevents();

    for(int i = 0; i < NLABELS; i++) {
        draw_step(si, i, i - 1);
        key_event_t ev = wait_press();
        if(ev.type == KEYEV_DOWN) {
            results[i].seen = true;
            results[i].key = ev.key;
            results[i].row = ev.row;
            results[i].col = ev.col;
        }
        /* Petite pause pour ne pas compter un rebond comme la touche suivante. */
        clearevents();
    }

    int seen = 0;
    for(int i = 0; i < NLABELS; i++) seen += results[i].seen;

    dclear(COL_BG);
    ui_header("Test clavier termine");
    dprint(8, 40, COL_FG, "%d touches vues sur %d.", seen, NLABELS);
    dtext(8, 70, COL_FG, "Ecrire le resultat dans KEYS.TXT");
    dtext(8, 86, COL_FG, "(racine du stockage) ?");
    dtext(8, 112, COL_MUTED, "Le fichier sert a remplir docs/KEYS.md.");
    ui_footer("EXE : ecrire   autre touche : quitter sans ecrire");
    dupdate();

    clearevents();
    key_event_t ev;
    do ev = waitevent(NULL); while(ev.type != KEYEV_DOWN);
    if(ev.key != KEY_EXE) return;

    bool ok = write_keys_txt(si);
    dclear(COL_BG);
    ui_header("KEYS.TXT");
    if(ok) dtext(8, 50, COL_OK, "Fichier KEYS.TXT ecrit.");
    else   dtext(8, 50, COL_WARN, "Echec de l'ecriture de KEYS.TXT.");
    ui_footer("Une touche pour revenir");
    dupdate();
    clearevents();
    do ev = waitevent(NULL); while(ev.type != KEYEV_DOWN);
}

void keytest_free(struct sysinfo const *si)
{
    clearevents();
    key_event_t last;
    memset(&last, 0, sizeof last);
    unsigned back_down_time = 0;
    bool back_down = false;
    int count = 0;

    while(1) {
        dclear(COL_BG);
        ui_header("Test clavier libre");
        if(count == 0) {
            dtext(8, 50, COL_FG, "Appuie sur une touche.");
        }
        else {
            char const *type = last.type == KEYEV_DOWN ? "appui" :
                               last.type == KEYEV_UP ? "relache" : "maintien";
            dprint(8, 44, COL_ACCENT, "%s", key_name(last.key, si->is_cg100));
            dprint(8, 70, COL_FG, "code gint : 0x%02x", last.key);
            dprint(8, 86, COL_FG, "rangee %d, colonne %d", last.row, last.col);
            dprint(8, 102, COL_FG, "evenement : %s", type);
            dprint(8, 118, COL_MUTED, "evenements recus : %d", count);
        }
        ui_footer("Quitter : maintenir BACK 1 s puis relacher");
        dupdate();

        key_event_t ev = waitevent(NULL);
        if(ev.type != KEYEV_DOWN && ev.type != KEYEV_UP && ev.type != KEYEV_HOLD)
            continue;
        last = ev;
        count++;

        if(ev.key == KEY_BACK && ev.type == KEYEV_DOWN) {
            back_down = true;
            back_down_time = ev.time;
        }
        /* ev.time avance à 128 Hz et reboucle : la différence sur 16 bits reste juste. */
        if(ev.key == KEY_BACK && ev.type == KEYEV_UP && back_down) {
            back_down = false;
            if((unsigned short)(ev.time - back_down_time) >= 128)
                return;
        }
    }
}
