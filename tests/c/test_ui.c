// Tests des ajouts du SDK pour le lanceur : liste, identifiants de touches,
// sortie d'urgence, état physique des touches, journal.
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "test.h"

static void test_list_navigation(void)
{
    plus_ui_list_t l;
    plus_ui_list_init(&l, 10, 4);
    CHECK_EQ(l.sel, 0);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_UP), PLUS_UI_MOVED);
    CHECK_EQ(l.sel, 9);          /* retour à la fin */
    CHECK_EQ(l.top, 6);          /* la sélection reste visible */
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_DOWN), PLUS_UI_MOVED);
    CHECK_EQ(l.sel, 0);
    CHECK_EQ(l.top, 0);
    plus_ui_list_key(&l, PLUS_KEY_PAGE_DOWN);
    CHECK_EQ(l.sel, 4);
    plus_ui_list_key(&l, PLUS_KEY_PAGE_DOWN);
    plus_ui_list_key(&l, PLUS_KEY_PAGE_DOWN);
    CHECK_EQ(l.sel, 9);          /* bornée */
    plus_ui_list_key(&l, PLUS_KEY_PAGE_UP);
    CHECK_EQ(l.sel, 5);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_OK), PLUS_UI_CHOSEN);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_EXE), PLUS_UI_CHOSEN);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_LEFT), PLUS_UI_LEFT);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_BACK), PLUS_UI_BACK);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_7), PLUS_UI_NONE);

    /* Liste vide : rien n'est choisi. */
    plus_ui_list_init(&l, 0, 4);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_OK), PLUS_UI_NONE);
    CHECK_EQ(plus_ui_list_key(&l, PLUS_KEY_DOWN), PLUS_UI_NONE);
    CHECK_EQ(l.sel, 0);
}

static void test_text_wrap(void)
{
    /* « un deux trois » en 8 caractères par ligne : 2 lignes. */
    int h = plus_ui_text_wrap(0, 0, 8 * PLUS_FONT_W, PLUS_BLACK, "un deux trois");
    CHECK_EQ(h, 2 * (PLUS_FONT_H + 2));
    /* Un mot trop long reste sur sa ligne sans boucler. */
    h = plus_ui_text_wrap(0, 0, 2 * PLUS_FONT_W, PLUS_BLACK, "anticonstitutionnel");
    CHECK_EQ(h, PLUS_FONT_H + 2);
    /* Les sauts de ligne sont respectés. */
    h = plus_ui_text_wrap(0, 0, 300, PLUS_BLACK, "a\nb\nc");
    CHECK_EQ(h, 3 * (PLUS_FONT_H + 2));
    CHECK_EQ(plus_ui_text_wrap(0, 0, 300, PLUS_BLACK, ""), 0);
}

static void test_key_ids(void)
{
    for(int k = 1; k < PLUS_KEY_COUNT; k++) {
        char const *id = plus_key_id((plus_key_t)k);
        CHECK(strcmp(id, "NONE") != 0);
        CHECK_EQ(plus_key_from_id(id), k);
        /* Uniquement de l'ASCII : les fichiers de config restent simples. */
        for(char const *p = id; *p; p++) CHECK((unsigned char)*p < 128);
    }
    CHECK_EQ(plus_key_from_id("up"), PLUS_KEY_UP);
    CHECK_EQ(plus_key_from_id("Tab_Next"), PLUS_KEY_TAB_NEXT);
    CHECK_EQ(plus_key_from_id("UPP"), PLUS_KEY_NONE);
    CHECK_EQ(plus_key_from_id("U"), PLUS_KEY_NONE);
    CHECK_EQ(plus_key_from_id(""), PLUS_KEY_NONE);
    CHECK_EQ(plus_key_from_id(NULL), PLUS_KEY_NONE);
    CHECK(!strcmp(plus_key_id(PLUS_KEY_NONE), "NONE"));
    CHECK(!strcmp(plus_key_id(PLUS_KEY_COUNT), "NONE"));
}

static void test_emergency_exit(void)
{
    /* Deux touches de la combinaison seulement : rien. */
    plus_headless_push_key(PLUS_KEY_SHIFT, true);
    plus_headless_push_key(PLUS_KEY_AC, true);
    plus_input_update();
    CHECK(!plus_emergency_requested());
    CHECK(!plus_input_quit_requested());

    plus_headless_push_key(PLUS_KEY_ALPHA, true);
    plus_input_update();
    CHECK(plus_emergency_requested());
    CHECK(plus_input_quit_requested());
    /* plus_input_wait_key s'arrête aussitôt. */
    CHECK_EQ(plus_input_wait_key(0), PLUS_KEY_NONE);

    /* plus_init remet tout à zéro. */
    plus_init();
    CHECK(!plus_emergency_requested());
}

static void test_emergency_by_events(void)
{
    plus_headless_push_key(PLUS_KEY_ALPHA, true);
    plus_headless_push_key(PLUS_KEY_SHIFT, true);
    plus_headless_push_key(PLUS_KEY_AC, true);
    plus_input_next();
    CHECK(plus_emergency_requested());
}

static void test_held(void)
{
    CHECK(!plus_input_held(PLUS_KEY_DEL));
    /* Appui fait « avant le lancement » : encore dans la file. */
    plus_headless_push_key(PLUS_KEY_DEL, true);
    CHECK(plus_input_held(PLUS_KEY_DEL));
    plus_headless_push_key(PLUS_KEY_DEL, false);
    CHECK(!plus_input_held(PLUS_KEY_DEL));
    CHECK(!plus_input_held(PLUS_KEY_NONE));
    CHECK(!plus_input_held(PLUS_KEY_COUNT));
}

static void test_log(void)
{
    plus_log_clear();
    CHECK_EQ(plus_log_count(), 0);
    CHECK(!strcmp(plus_log_line(0), ""));
    plus_log("ligne %d", 1);
    CHECK_EQ(plus_log_count(), 1);
    CHECK(!strcmp(plus_log_line(0), "ligne 1"));

    for(int i = 2; i <= PLUS_LOG_LINES + 5; i++) plus_log("ligne %d", i);
    CHECK_EQ(plus_log_count(), PLUS_LOG_LINES);
    CHECK(!strcmp(plus_log_line(0), "ligne 6"));   /* les plus anciennes partent */
    char last[32];
    snprintf(last, sizeof last, "ligne %d", PLUS_LOG_LINES + 5);
    CHECK(!strcmp(plus_log_line(PLUS_LOG_LINES - 1), last));

    /* Une ligne trop longue est tronquée. */
    plus_log("%0100d", 7);
    CHECK_EQ((int)strlen(plus_log_line(PLUS_LOG_LINES - 1)), PLUS_LOG_WIDTH - 1);
}

static void test_sys_info(void)
{
    int h = -1, m = -1;
    CHECK(!plus_sys_clock(&h, &m));      /* pas d'horloge sans fenêtre */
    CHECK_EQ(plus_sys_mem_free(), -1);
    CHECK(!strcmp(plus_sys_os_version(), "PC"));
    CHECK(plus_sys_os_tested());
}

struct test_case const ui_tests[] = {
    { "list_navigation", test_list_navigation },
    { "text_wrap", test_text_wrap },
    { "key_ids", test_key_ids },
    { "emergency_exit", test_emergency_exit },
    { "emergency_by_events", test_emergency_by_events },
    { "held", test_held },
    { "log", test_log },
    { "sys_info", test_sys_info },
    { NULL, NULL },
};
