// plus_shots : fait tourner PlusOS sans fenêtre avec des touches scriptées et
// enregistre des images (PPM) pour le README et le site.
//
//   plus_shots <dossier>
//
// Écrit <dossier>/<nom>.ppm pour chaque capture, et la liste des images de
// l'animation dans <dossier>/anim.txt (nom et durée en ms). Le script
// tools/make_screenshots.py en fait des PNG et un GIF.
#include <plus/plus.h>
#include <headless.h>
#include <stdio.h>
#include <string.h>
#include "lc.h"
#include "snake/snake.h"
#include "g2048/g2048.h"
#include "blocs/blocs.h"
#include "mines/mines.h"
#include "aligne4/aligne4.h"
#include "morpion/morpion.h"
#include "bricks/bricks.h"
#include "pong/pong.h"
#include "envol/envol.h"
#include "sudoku/sudoku.h"
#include "memoire/memoire.h"
#include "dedale/dedale.h"
#include "cubes/cubes.h"
#include "sauts/sauts.h"

static char const *dir;
static FILE *anim;
static int anim_n;

static void save(char const *name)
{
    char path[600];
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    if(!plus_headless_write_ppm(path, 1)) fprintf(stderr, "Écriture impossible : %s\n", path);
}

/* Une image de l'animation, affichée ms millisecondes. */
static void frame(int ms)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    char name[32];
    snprintf(name, sizeof name, "anim_%03d", anim_n++);
    save(name);
    fprintf(anim, "%s %d\n", name, ms);
}

/* Après une action : enregistre les images de l'animation (sélection qui
   glisse, transition, défilement), puis garde l'image finale hold ms. */
static void act(int hold)
{
    for(int i = 0; i < 10; i++) {
        plus_headless_advance(30);
        if(!launcher_frame()) break;
        char name[32];
        snprintf(name, sizeof name, "anim_%03d", anim_n++);
        save(name);
        fprintf(anim, "%s %d\n", name, 30);
    }
    nav_dirty();
    launcher_frame();
    char name[32];
    snprintf(name, sizeof name, "anim_%03d", anim_n++);
    save(name);
    fprintf(anim, "%s %d\n", name, hold);
}

static void shot(char const *name)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    save(name);
}

static void key(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static int course_index(char const *id)
{
    for(int i = 0; i < lc_course_count; i++)
        if(!strcmp(lc_courses[i].id, id)) return i;
    return 0;
}

static void open_game(int index)
{
    nav_home();
    key(PLUS_KEY_BACK);
    for(int i = 0; i < 20; i++) key(PLUS_KEY_LEFT);
    for(int i = 0; i < index + 3; i++) key(PLUS_KEY_RIGHT);   /* après Dédale, Cubes, Sauts */
    key(PLUS_KEY_OK);
}

int main(int argc, char **argv)
{
    if(argc < 2) {
        fprintf(stderr, "Usage : plus_shots <dossier>\n");
        return 2;
    }
    dir = argv[1];
    char path[600];
    snprintf(path, sizeof path, "%s/anim.txt", dir);
    anim = fopen(path, "w");
    if(!anim || !plus_init()) return 1;
    plus_headless_set_data_dir(dir);
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_rand_seed(2026);

    /* --- Animation : démarrage puis visite du menu --- */
    launcher_init(false);
    for(int i = 0; i < 36; i++) {
        frame(i == 35 ? 500 : 25);
        plus_headless_advance(25);
    }
    plus_headless_advance(100);
    launcher_frame();                       /* fin de l'animation : accueil */
    act(900);
    for(int i = 0; i < 3; i++) { key(PLUS_KEY_RIGHT); act(300); }
    key(PLUS_KEY_DOWN); act(300);
    key(PLUS_KEY_TAB_NEXT); act(700);                     /* Cours */
    key(PLUS_KEY_OK); act(700);                           /* fiche Dérivées */
    for(int i = 0; i < 5; i++) { key(PLUS_KEY_DOWN); act(150); }
    key(PLUS_KEY_PAGE_DOWN); act(900);
    key(PLUS_KEY_OK); act(700);                           /* sommaire */
    key(PLUS_KEY_DOWN); act(250);
    key(PLUS_KEY_DOWN); act(400);
    key(PLUS_KEY_OK); act(900);
    key(PLUS_KEY_BACK); act(500);                         /* retour */
    key(PLUS_KEY_TAB_NEXT); act(300);
    key(PLUS_KEY_TAB_NEXT); act(500);                     /* Réglages */
    key(PLUS_KEY_RIGHT); act(200);
    key(PLUS_KEY_OK); act(700);                           /* thème Sombre */
    key(PLUS_KEY_TAB_NEXT); act(500);                     /* Jeux */
    for(int i = 0; i < 12; i++) key(PLUS_KEY_LEFT);
    for(int i = 0; i < 5; i++) key(PLUS_KEY_RIGHT);
    act(400);                                             /* sur Blocs */
    key(PLUS_KEY_OK); act(900);                           /* Blocs : titre */
    key(PLUS_KEY_OK);
    for(int i = 0; i < 36; i++) {                           /* une partie */
        int piece = i / 6;
        if(i % 6 == 1) {
            /* Chaque pièce va vers une autre colonne. */
            static int const target[6] = { -4, 3, -1, 1, -3, 4 };
            int dx = target[piece % 6];
            for(int k = 0; k < (dx < 0 ? -dx : dx); k++)
                key(dx < 0 ? PLUS_KEY_LEFT : PLUS_KEY_RIGHT);
        }
        if(i % 6 == 3 && piece % 2) key(PLUS_KEY_UP);
        if(i % 6 == 5) key(PLUS_KEY_EXE);
        plus_headless_advance(120);
        frame(120);
    }
    fclose(anim);

    /* --- Captures fixes --- */
    settings.theme = 0;
    settings_apply();
    nav_home();
    key(PLUS_KEY_BACK);
    for(int i = 0; i < 12; i++) key(PLUS_KEY_LEFT);
    shot("home");

    settings.theme = 1;
    settings_apply();
    key(PLUS_KEY_SETTINGS);
    shot("settings_dark");
    settings.theme = 0;
    settings_apply();

    lc_open_secret();
    shot("secret");
    nav_home();

    /* Cours : l'onglet, puis deux fiches */
    settings.last_cat = CAT_COURSES;
    shot("cours");
    lc_open_course(course_index("derivees"));
    key(PLUS_KEY_PAGE_DOWN);
    shot("cours_derivees");
    nav_home();
    lc_open_course(course_index("pythagore_thales"));
    key(PLUS_KEY_PAGE_DOWN);
    shot("cours_pythagore");
    nav_home();
    lc_open_course(course_index("second_degre"));
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    shot("cours_second_degre");
    nav_home();
    lc_open_course(course_index("probabilites"));
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    shot("cours_probabilites");
    nav_home();
    lc_open_course(course_index("newton"));
    shot("cours_newton");
    nav_home();

    /* Outils */
    settings.last_cat = CAT_TOOLS;
    shot("outils");
    nav_push(&screen_chrono);
    key(PLUS_KEY_EXE);
    key(PLUS_KEY_OK);
    plus_headless_advance(14820);
    key(PLUS_KEY_EXE);
    plus_headless_advance(11350);
    key(PLUS_KEY_EXE);
    plus_headless_advance(3210);
    key(PLUS_KEY_OK);
    shot("chrono");
    nav_home();
    nav_push(&screen_convert);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_DEL);
    key(PLUS_KEY_3);
    key(PLUS_KEY_7);
    key(PLUS_KEY_DOWN);
    key(PLUS_KEY_DOWN);
    key(PLUS_KEY_RIGHT);
    shot("convertisseur");
    nav_home();
    settings.last_cat = CAT_GAMES;

    open_game(0);
    shot("snake_title");
    key(PLUS_KEY_OK);
    for(int i = 0; i < 9; i++) {
        snake_set_food(snake_state()->body[0].x + 1, snake_state()->body[0].y);
        snake_advance();
    }
    game_snake.key(PLUS_KEY_UP, false); snake_advance(); snake_advance();
    game_snake.key(PLUS_KEY_LEFT, false); snake_advance();
    snake_set_food(9, 3);
    shot("snake");

    open_game(1);
    key(PLUS_KEY_OK);
    uint8_t (*g)[G2048_N] = g2048_grid();
    static uint8_t const tiles[16] = { 1, 2, 0, 1, 3, 5, 2, 0, 6, 7, 4, 1, 11, 9, 8, 3 };
    for(int i = 0; i < 16; i++) g[i / 4][i % 4] = tiles[i];
    g2048_set_score(5280);
    shot("2048");

    open_game(2);
    key(PLUS_KEY_OK);
    struct blocs_state *b = blocs_state();
    static char const *const pile[] = {
        "..........", ".......4..", "......44..", "1.....63..",
        "11...6633.", "1222.66322", "1225577722", "3355577422",
    };
    for(int r = 0; r < 8; r++)
        for(int x = 0; x < BLOCS_W; x++) {
            char c = pile[r][x];
            b->board[BLOCS_H - 8 + r][x] = (uint8_t)(c == '.' ? 0 : c - '0');
        }
    b->score = 3420;
    b->lines = 12;
    b->level = 2;
    b->cur.y = 8;
    shot("blocs");

    open_game(3);
    key(PLUS_KEY_OK);
    struct bricks_state *br = bricks_state();
    for(int c = 2; c < 7; c++) br->hp[3][c] = 0;
    br->hp[2][4] = br->hp[2][5] = 0;
    br->stuck = false;
    br->bx = 230 * BR_FX;
    br->by = 140 * BR_FX;
    br->score = 180;
    shot("bricks");

    open_game(4);
    key(PLUS_KEY_OK);
    plus_rand_seed(7);
    mines_reveal(4, 4);
    struct mines_state *m = mines_state();
    m->cx = 11; m->cy = 3;
    shot("mines");

    open_game(5);
    key(PLUS_KEY_OK);
    struct aligne4_state *a = aligne4_state();
    a->cell[5][3] = A4_PLAYER; a->cell[5][4] = A4_CPU; a->cell[4][3] = A4_PLAYER;
    a->cell[5][2] = A4_CPU; a->cell[4][4] = A4_PLAYER; a->cell[3][3] = A4_CPU;
    a->cursor = 2;
    shot("aligne4");

    open_game(6);
    key(PLUS_KEY_OK);
    struct morpion_state *mp = morpion_state();
    mp->cell[4] = MP_PLAYER; mp->cell[0] = MP_CPU; mp->cell[8] = MP_PLAYER;
    mp->cell[2] = MP_CPU;
    mp->cursor = 1;
    shot("morpion");

    open_game(7);
    key(PLUS_KEY_OK);
    struct pong_state *p = pong_state();
    p->player = 4; p->cpu = 3;
    p->serve_wait = 0;
    p->bx = 250 * PONG_FX; p->by = 90 * PONG_FX;
    p->cpu_y = 100; p->player_y = 150;
    shot("pong");

    open_game(8);
    key(PLUS_KEY_OK);
    struct envol_state *e = envol_state();
    e->started = true;
    e->score = 12;
    e->cols[0].x = 150 * ENVOL_FX; e->cols[0].gap_y = 112; e->cols[0].gap_h = 66;
    e->cols[1].x = 290 * ENVOL_FX; e->cols[1].gap_y = 84; e->cols[1].gap_h = 66;
    e->y = 104 * ENVOL_FX; e->vy = -20;
    e->ticks = 300;
    shot("envol");

    open_game(9);
    key(PLUS_KEY_OK);
    struct sudoku_state *su = sudoku_state();
    int filled = 0;
    for(int i = 0; i < 81 && filled < 14; i++)
        if(!su->given[i]) { su->grid[i] = su->solution[i]; filled++; }
    su->cursor = 40;
    su->start_ms = (uint32_t)0 - 154000u;   /* 2 min 34 au chrono */
    shot("sudoku");

    open_game(10);
    key(PLUS_KEY_OK);
    struct memoire_state *me = memoire_state();
    me->len = 6;
    me->best_len = 5;
    me->phase = MEM_INPUT;
    me->lit = 1;
    me->lit_until = 100000;
    shot("memoire");

    /* Orbite : quelques secondes de jeu, en tirant. */
    open_game(11);
    key(PLUS_KEY_OK);
    plus_rand_seed(11);
    for(int i = 0; i < 60; i++) {
        if(i % 4 == 0) key(PLUS_KEY_OK);
        if(i % 20 == 5) key(PLUS_KEY_LEFT);
        plus_headless_advance(50);
        launcher_frame();
    }
    shot("orbite");

    /* Caisses : premier niveau, après quelques pas. */
    open_game(12);
    key(PLUS_KEY_OK);
    key(PLUS_KEY_LEFT);
    key(PLUS_KEY_UP);
    shot("caisses");

    /* Solitaire : une donne fixe, après quelques tirages de la pioche. */
    open_game(13);
    plus_rand_seed(5);
    key(PLUS_KEY_OK);
    for(int i = 0; i < 3; i++) {
        plus_headless_advance(50);
        launcher_frame();
    }
    shot("solitaire");

    /* Sauts : en plein saut au-dessus du premier trou, puis le niveau 3. */
    nav_home();
    key(PLUS_KEY_BACK);
    for(int i = 0; i < 20; i++) key(PLUS_KEY_LEFT);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_OK);
    key(PLUS_KEY_OK);
    game_sauts.start();
    for(int i = 0; i < 212; i++) {
        if(i == 186) sauts_press_jump();
        sauts_tick(1, i >= 186);
    }
    shot("sauts");
    sauts_load_level(2);
    sauts_state()->lives = 2;
    for(int i = 0; i < 70; i++) sauts_tick(1, false);
    shot("sauts_nuit");

    /* --- 3D : Dédale, depuis le plus long couloir --- */
    nav_home();
    key(PLUS_KEY_BACK);
    for(int i = 0; i < 16; i++) key(PLUS_KEY_LEFT);
    key(PLUS_KEY_OK);
    key(PLUS_KEY_OK);
    plus_rand_seed(31);
    game_dedale.start();
    dedale_build_level(3);
    struct dedale_state *dd = dedale_state();
    int32_t best = 0, bx = dd->px, by = dd->py;
    int ba = 0;
    for(int y = 1; y < dd->size - 1; y++)
        for(int x = 1; x < dd->size - 1; x++) {
            if(dd->map[y][x]) continue;
            for(int ang = 0; ang < 1024; ang += 256) {
                dd->px = x * DD_ONE + DD_ONE / 2;
                dd->py = y * DD_ONE + DD_ONE / 2;
                dd->angle = ang;
                int32_t dist = dedale_cast(0);
                if(dist > best) { best = dist; bx = dd->px; by = dd->py; ba = ang; }
            }
        }
    dd->px = bx; dd->py = by; dd->angle = ba + 12;
    /* Un cristal un peu plus loin dans le couloir */
    dd->crystals[0].x = bx + plus_cos(ba) * 3 / 4 * (DD_ONE / PLUS_Q14) * 4;
    dd->crystals[0].y = by + plus_sin(ba) * 3 / 4 * (DD_ONE / PLUS_Q14) * 4;
    dd->crystals[0].taken = false;
    for(int y = 0; y < dd->size; y++)
        for(int x = 0; x < dd->size; x++) {
            int ddx = x - (bx >> DD_FX), ddy = y - (by >> DD_FX);
            if(ddx * ddx + ddy * ddy <= 30) dd->seen[y][x] = true;
        }
    dd->show_map = true;
    dd->score = 350;
    shot("dedale");

    /* --- 3D : Cubes, vue dégagée et petite construction --- */
    nav_home();
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_OK);
    key(PLUS_KEY_OK);
    plus_rand_seed(77);
    game_cubes.start();
    struct cubes_state *cb = cubes_state();
    /* Une petite maison au milieu du monde : murs de planches, fenêtres en
       verre, rangée de briques en haut. */
    int hx0 = 15, hz0 = 14;
    for(int dz = 0; dz < 5; dz++)
        for(int dx = 0; dx < 5; dx++) {
            bool edge = dx == 0 || dx == 4 || dz == 0 || dz == 4;
            int ground = 0;
            while(ground < CB_WY - 1 && cubes_get(hx0 + dx, ground + 1, hz0 + dz) != CB_AIR) ground++;
            for(int dy = 1; dy <= 3 && edge; dy++) {
                uint8_t blk = dy == 3 ? CB_BRICK : CB_PLANKS;
                if(dy == 2 && (dx == 2 || dz == 2)) blk = CB_GLASS;
                cb->blocks[ground + dy][hz0 + dz][hx0 + dx] = blk;
            }
        }
    cb->fast = false;
    cb->placed = 52;
    cb->selected = CB_BRICK;
    /* Pour les captures seulement : pas d'arbre collé à la caméra. */
    static int const cams[2][2] = { {5, 5}, {2, 16} };
    for(int k = 0; k < 2; k++)
        for(int y = 0; y < CB_WY; y++)
            for(int z = 0; z < CB_WZ; z++)
                for(int x = 0; x < CB_WX; x++) {
                    int ex = x - cams[k][0], ez = z - cams[k][1];
                    uint8_t blk = cb->blocks[y][z][x];
                    if(ex * ex + ez * ez <= 36 && (blk == CB_LEAVES || blk == CB_WOOD))
                        cb->blocks[y][z][x] = CB_AIR;
                }
    /* Vue d'ensemble depuis un coin, en hauteur */
    cb->x = 5 * CB_ONE;
    cb->z = 5 * CB_ONE;
    cb->y = 12 * CB_ONE;
    cb->yaw = 128;
    cb->pitch = -45;
    shot("cubes");
    /* Paysage avec l'horizon et le ciel */
    cb->x = 2 * CB_ONE;
    cb->z = 16 * CB_ONE;
    cb->y = 11 * CB_ONE;
    cb->yaw = 0;
    cb->pitch = -35;
    shot("cubes_paysage");

    nav_home();
    nav_push(&screen_about);
    shot("about");

    plus_quit();
    printf("Captures écrites dans %s\n", dir);
    return 0;
}
