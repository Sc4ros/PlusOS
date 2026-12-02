// Tests de rendu : la scène de démo est dessinée avec des entrées scriptées,
// et le CRC32 de chaque image est comparé à tests/c/golden.txt.
//
// Pour accepter un nouveau rendu (après une modification voulue) :
//   PLUS_UPDATE_GOLDEN=1 plus_tests render
// Les captures PPM sont écrites dans <build>/tests/c/data pour les regarder.
#include <plus/plus.h>
#include <headless.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"
#include "test.h"

struct shot {
    char name[48];
    uint32_t crc;
};

#define MAX_SHOTS 64
/* Images de référence dans golden.txt, tous tests confondus. */
#define MAX_GOLDEN 512
static struct shot shots[MAX_SHOTS];
static int nshots = 0;

void golden_take(char const *name)
{
    if(nshots == MAX_SHOTS) { CHECK(false); return; }
    snprintf(shots[nshots].name, sizeof shots[0].name, "%s", name);
    shots[nshots].crc = plus_headless_fb_crc();
    nshots++;

    char path[600];
    snprintf(path, sizeof path, "%s/%s.ppm", PLUS_TEST_DATA, name);
    plus_headless_write_ppm(path, 2);
}

/* Joue une séquence de touches dans la scène, une image par touche. */
static void play(struct demo_state *st, plus_key_t const *keys, int n)
{
    for(int i = 0; i < n; i++) {
        plus_headless_tap(keys[i]);
        plus_event_t ev;
        while((ev = plus_input_next()).type != PLUS_EV_NONE)
            if(ev.type == PLUS_EV_DOWN) scene_key(st, ev.key);
        st->frame++;
        scene_draw(st);
        plus_gfx_present();
    }
}

/* Toutes les références du fichier (plusieurs groupes de tests s'y partagent
   les lignes). */
static int read_all(struct shot *out, int max)
{
    FILE *fp = fopen(PLUS_GOLDEN_FILE, "r");
    if(!fp) return 0;
    char line[128], n[48];
    unsigned long v;
    int count = 0;
    while(count < max && fgets(line, sizeof line, fp)) {
        if(line[0] == '#') continue;
        if(sscanf(line, "%47s %lx", n, &v) != 2) continue;
        snprintf(out[count].name, sizeof out[0].name, "%s", n);
        out[count].crc = (uint32_t)v;
        count++;
    }
    fclose(fp);
    return count;
}

static void write_golden(void)
{
    static struct shot all[MAX_GOLDEN + MAX_SHOTS];
    int count = read_all(all, MAX_GOLDEN);
    for(int i = 0; i < nshots; i++) {
        int j = 0;
        while(j < count && strcmp(all[j].name, shots[i].name)) j++;
        if(j == count) count++;
        all[j] = shots[i];
    }

    FILE *fp = fopen(PLUS_GOLDEN_FILE, "w");
    if(!fp) { CHECK(false); return; }
    fprintf(fp, "# CRC32 des images de référence (tests/c/test_render.c).\n");
    fprintf(fp, "# Régénérer : PLUS_UPDATE_GOLDEN=1 plus_tests render\n");
    for(int i = 0; i < count; i++)
        fprintf(fp, "%s %08lx\n", all[i].name, (unsigned long)all[i].crc);
    fclose(fp);
    printf("  %s mis à jour (%d images)\n", PLUS_GOLDEN_FILE, nshots);
}

void golden_check(void)
{
    char const *update = getenv("PLUS_UPDATE_GOLDEN");
    if(update && *update == '1') {
        write_golden();
        nshots = 0;
        return;
    }
    static struct shot all[MAX_GOLDEN];
    int count = read_all(all, MAX_GOLDEN);
    for(int i = 0; i < nshots; i++) {
        int j = 0;
        while(j < count && strcmp(all[j].name, shots[i].name)) j++;
        if(j == count) {
            printf("  pas de référence pour %s (CRC %08lx) : lancer avec "
                "PLUS_UPDATE_GOLDEN=1\n", shots[i].name, (unsigned long)shots[i].crc);
            CHECK(false);
            continue;
        }
        if(all[j].crc != shots[i].crc)
            printf("  %s : CRC %08lx, attendu %08lx (capture : %s/%s.ppm)\n",
                shots[i].name, (unsigned long)shots[i].crc, (unsigned long)all[j].crc,
                PLUS_TEST_DATA, shots[i].name);
        CHECK_EQ(shots[i].crc, all[j].crc);
    }
    nshots = 0;
}

static void test_demo_scene(void)
{
    struct demo_state st;
    scene_init(&st);

    scene_draw(&st);
    golden_take("demo_initial");

    static plus_key_t const moves[] = {
        PLUS_KEY_LEFT, PLUS_KEY_LEFT, PLUS_KEY_UP, PLUS_KEY_PLUS, PLUS_KEY_PLUS,
    };
    play(&st, moves, 5);
    golden_take("demo_moved");

    static plus_key_t const lang[] = { PLUS_KEY_OK };
    play(&st, lang, 1);
    golden_take("demo_english");
    plus_i18n_set_lang(PLUS_LANG_FR);

    /* Curseur poussé contre les bords : rien ne doit déborder. */
    static plus_key_t const corner[] = {
        PLUS_KEY_RIGHT, PLUS_KEY_RIGHT, PLUS_KEY_RIGHT, PLUS_KEY_DOWN, PLUS_KEY_DOWN,
    };
    for(int k = 0; k < 60; k++) play(&st, corner, 5);
    golden_take("demo_corner");

    /* Le même état redessiné donne la même image. */
    uint32_t again = plus_headless_fb_crc();
    scene_draw(&st);
    CHECK_EQ(plus_headless_fb_crc(), again);

    golden_check();
}

struct test_case const render_tests[] = {
    { "demo_scene", test_demo_scene },
    { NULL, NULL },
};
