// Tests du clavier (état, événements, répétition) et du temps.
#include <plus/plus.h>
#include <headless.h>
#include "test.h"

static void test_state(void)
{
    CHECK(!plus_key_down(PLUS_KEY_OK));
    plus_headless_push_key(PLUS_KEY_OK, true);
    plus_input_update();
    CHECK(plus_key_down(PLUS_KEY_OK));
    CHECK(plus_key_pressed(PLUS_KEY_OK));
    CHECK(!plus_key_released(PLUS_KEY_OK));

    plus_input_update();   /* image suivante : toujours enfoncée, plus « pressée » */
    CHECK(plus_key_down(PLUS_KEY_OK));
    CHECK(!plus_key_pressed(PLUS_KEY_OK));

    plus_headless_push_key(PLUS_KEY_OK, false);
    plus_input_update();
    CHECK(!plus_key_down(PLUS_KEY_OK));
    CHECK(plus_key_released(PLUS_KEY_OK));

    /* Appui et relâchement dans la même image : les deux sont vus. */
    plus_headless_tap(PLUS_KEY_EXE);
    plus_input_update();
    CHECK(plus_key_pressed(PLUS_KEY_EXE));
    CHECK(plus_key_released(PLUS_KEY_EXE));
    CHECK(!plus_key_down(PLUS_KEY_EXE));

    /* Touches invalides : refusées sans plantage. */
    CHECK(!plus_key_down(PLUS_KEY_NONE));
    CHECK(!plus_key_down(PLUS_KEY_COUNT));
    CHECK(!plus_key_pressed((plus_key_t)-3));
}

static void test_events(void)
{
    plus_headless_tap(PLUS_KEY_7);
    plus_headless_push_key(PLUS_KEY_7, false);   /* relâchement en double : ignoré */
    plus_event_t ev = plus_input_next();
    CHECK_EQ(ev.type, PLUS_EV_DOWN);
    CHECK_EQ(ev.key, PLUS_KEY_7);
    ev = plus_input_next();
    CHECK_EQ(ev.type, PLUS_EV_UP);
    CHECK_EQ(ev.key, PLUS_KEY_7);
    ev = plus_input_next();
    CHECK_EQ(ev.type, PLUS_EV_NONE);
}

static void test_repeat(void)
{
    plus_headless_push_key(PLUS_KEY_LEFT, true);
    plus_event_t ev = plus_input_next();
    CHECK_EQ(ev.type, PLUS_EV_DOWN);

    plus_headless_advance(399);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);
    plus_headless_advance(1);                    /* 400 ms : première répétition */
    ev = plus_input_next();
    CHECK_EQ(ev.type, PLUS_EV_REPEAT);
    CHECK_EQ(ev.key, PLUS_KEY_LEFT);
    plus_headless_advance(99);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);
    plus_headless_advance(1);                    /* puis toutes les 100 ms */
    CHECK_EQ(plus_input_next().type, PLUS_EV_REPEAT);

    /* Un long retard ne produit qu'une répétition, pas une rafale. */
    plus_headless_advance(1000);
    CHECK_EQ(plus_input_next().type, PLUS_EV_REPEAT);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);

    plus_headless_push_key(PLUS_KEY_LEFT, false);
    CHECK_EQ(plus_input_next().type, PLUS_EV_UP);
    plus_headless_advance(1000);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);

    /* Les autres touches ne se répètent pas par défaut... */
    plus_headless_push_key(PLUS_KEY_5, true);
    CHECK_EQ(plus_input_next().type, PLUS_EV_DOWN);
    plus_headless_advance(1000);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);
    plus_headless_push_key(PLUS_KEY_5, false);
    plus_input_next();

    /* ... sauf si on le demande. */
    plus_input_set_repeat(200, 50, true);
    plus_headless_push_key(PLUS_KEY_5, true);
    CHECK_EQ(plus_input_next().type, PLUS_EV_DOWN);
    plus_headless_advance(200);
    CHECK_EQ(plus_input_next().type, PLUS_EV_REPEAT);

    /* Répétition désactivée. */
    plus_input_set_repeat(0, 0, false);
    plus_headless_advance(1000);
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);
}

static void test_wait_key(void)
{
    plus_headless_tap(PLUS_KEY_UP);
    CHECK_EQ(plus_input_wait_key(0), PLUS_KEY_UP);

    /* Délai dépassé : l'horloge simulée avance pendant l'attente. */
    uint32_t t0 = plus_time_ms();
    CHECK_EQ(plus_input_wait_key(250), PLUS_KEY_NONE);
    uint32_t waited = plus_time_ms() - t0;
    CHECK(waited >= 250 && waited < 260);

    /* Attente sans limite et sans touche : la fermeture finit par être demandée. */
    plus_headless_set_idle_limit(500);
    CHECK_EQ(plus_input_wait_key(0), PLUS_KEY_NONE);
    CHECK(plus_input_quit_requested());
}

static void test_clear(void)
{
    plus_headless_tap(PLUS_KEY_1);
    plus_headless_push_key(PLUS_KEY_2, true);
    plus_input_clear();
    CHECK_EQ(plus_input_next().type, PLUS_EV_NONE);
    CHECK(plus_key_down(PLUS_KEY_2));    /* l'état reste juste */
    CHECK(!plus_key_pressed(PLUS_KEY_2));
}

static void test_queue_overflow(void)
{
    /* Plus d'événements que la file n'en contient : les plus anciens sont perdus,
       les derniers restent dans l'ordre. */
    for(int i = 0; i < 40; i++) plus_headless_tap(i % 2 ? PLUS_KEY_1 : PLUS_KEY_2);
    int n = 0;
    plus_event_t ev, last = { PLUS_EV_NONE, PLUS_KEY_NONE, 0 };
    while((ev = plus_input_next()).type != PLUS_EV_NONE) { last = ev; n++; }
    CHECK_EQ(n, 32);
    CHECK_EQ(last.type, PLUS_EV_UP);
    CHECK_EQ(last.key, PLUS_KEY_1);
}

static void test_key_names(void)
{
    for(int k = 1; k < PLUS_KEY_COUNT; k++) {
        char const *name = plus_key_name((plus_key_t)k);
        CHECK(name != NULL);
        CHECK(name[0] != '?');
    }
    CHECK(plus_key_name(PLUS_KEY_COUNT)[0] == '?');
}

static void test_time(void)
{
    uint32_t t0 = plus_time_ms();
    plus_time_sleep_ms(40);
    CHECK_EQ(plus_time_ms() - t0, 40);

    /* Cadence : 25 images/s = 40 ms par image. */
    plus_frame_set_fps(25);
    plus_frame_wait();
    uint32_t t1 = plus_time_ms();
    plus_headless_advance(10);          /* l'image a pris 10 ms */
    CHECK_EQ(plus_frame_wait(), 40);    /* on attend les 30 restantes */
    CHECK_EQ(plus_time_ms() - t1, 40);
    plus_headless_advance(55);          /* image trop lente : pas d'attente */
    CHECK_EQ(plus_frame_wait(), 55);
}

struct test_case const input_tests[] = {
    { "state", test_state },
    { "events", test_events },
    { "repeat", test_repeat },
    { "wait_key", test_wait_key },
    { "clear", test_clear },
    { "queue_overflow", test_queue_overflow },
    { "key_names", test_key_names },
    { "time", test_time },
    { NULL, NULL },
};
