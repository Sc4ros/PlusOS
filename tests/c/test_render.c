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
    char const *name;
    uint32_t crc;
};

#define MAX_SHOTS 16
static struct shot shots[MAX_SHOTS];
static int nshots = 0;

static void take(char const *name)
{
    if(nshots == MAX_SHOTS) return;
    shots[nshots].name = name;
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

static bool read_golden(char const *name, uint32_t *crc)
{
    FILE *fp = fopen(PLUS_GOLDEN_FILE, "r");
    if(!fp) return false;
    char line[128], n[64];
    unsigned long v;
    bool found = false;
    while(fgets(line, sizeof line, fp)) {
        if(line[0] == '#') continue;
        if(sscanf(line, "%63s %lx", n, &v) == 2 && !strcmp(n, name)) {
            *crc = (uint32_t)v;
            found = true;
            break;
        }
    }
    fclose(fp);
    return found;
}

static void write_golden(void)
{
    FILE *fp = fopen(PLUS_GOLDEN_FILE, "w");
    if(!fp) { CHECK(false); return; }
    fprintf(fp, "# CRC32 des images de référence (tests/c/test_render.c).\n");
    fprintf(fp, "# Régénérer : PLUS_UPDATE_GOLDEN=1 plus_tests render\n");
    for(int i = 0; i < nshots; i++)
        fprintf(fp, "%s %08lx\n", shots[i].name, (unsigned long)shots[i].crc);
    fclose(fp);
    printf("  %s mis à jour (%d images)\n", PLUS_GOLDEN_FILE, nshots);
}

static void test_demo_scene(void)
{
    nshots = 0;
    struct demo_state st;
    scene_init(&st);

    scene_draw(&st);
    take("demo_initial");

    static plus_key_t const moves[] = {
        PLUS_KEY_LEFT, PLUS_KEY_LEFT, PLUS_KEY_UP, PLUS_KEY_PLUS, PLUS_KEY_PLUS,
    };
    play(&st, moves, 5);
    take("demo_moved");

    static plus_key_t const lang[] = { PLUS_KEY_OK };
    play(&st, lang, 1);
    take("demo_english");
    plus_i18n_set_lang(PLUS_LANG_FR);

    /* Curseur poussé contre les bords : rien ne doit déborder. */
    static plus_key_t const corner[] = {
        PLUS_KEY_RIGHT, PLUS_KEY_RIGHT, PLUS_KEY_RIGHT, PLUS_KEY_DOWN, PLUS_KEY_DOWN,
    };
    for(int k = 0; k < 60; k++) play(&st, corner, 5);
    take("demo_corner");

    /* Le même état redessiné donne la même image. */
    uint32_t again = plus_headless_fb_crc();
    scene_draw(&st);
    CHECK_EQ(plus_headless_fb_crc(), again);

    char const *update = getenv("PLUS_UPDATE_GOLDEN");
    if(update && *update == '1') {
        write_golden();
        return;
    }
    for(int i = 0; i < nshots; i++) {
        uint32_t ref;
        if(!read_golden(shots[i].name, &ref)) {
            printf("  pas de référence pour %s (CRC %08lx) : lancer avec "
                "PLUS_UPDATE_GOLDEN=1\n", shots[i].name, (unsigned long)shots[i].crc);
            CHECK(false);
            continue;
        }
        if(ref != shots[i].crc)
            printf("  %s : CRC %08lx, attendu %08lx (capture : %s/%s.ppm)\n",
                shots[i].name, (unsigned long)shots[i].crc, (unsigned long)ref,
                PLUS_TEST_DATA, shots[i].name);
        CHECK_EQ(shots[i].crc, ref);
    }
}

struct test_case const render_tests[] = {
    { "demo_scene", test_demo_scene },
    { NULL, NULL },
};
