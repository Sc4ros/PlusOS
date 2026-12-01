// Tests des outils : chronomètre, minuteur, convertisseur, fichiers.
#include <plus/plus.h>
#include <headless.h>
#include <math.h>
#include <string.h>
#include "lc.h"
#include "test.h"

static void key(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static void start_launcher(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_fs_remove(LC_CFG_FILE);
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();
}

static void test_chrono(void)
{
    start_launcher();
    nav_push(&screen_chrono);
    key(PLUS_KEY_EXE);                         /* remise à zéro au départ */
    CHECK_EQ(chrono_elapsed(), 0);
    key(PLUS_KEY_OK);                          /* départ */
    plus_headless_advance(1234);
    CHECK_EQ(chrono_elapsed(), 1234);
    key(PLUS_KEY_EXE);                         /* tour */
    plus_headless_advance(500);
    key(PLUS_KEY_OK);                          /* arrêt */
    plus_headless_advance(5000);
    CHECK_EQ(chrono_elapsed(), 1734);          /* arrêté : il ne bouge plus */
    key(PLUS_KEY_OK);                          /* reprise */
    plus_headless_advance(266);
    CHECK_EQ(chrono_elapsed(), 2000);
    key(PLUS_KEY_BACK);                        /* il continue en arrière-plan */
    plus_headless_advance(1000);
    CHECK_EQ(chrono_elapsed(), 3000);
    nav_push(&screen_chrono);
    key(PLUS_KEY_OK);
    key(PLUS_KEY_EXE);                         /* arrêté puis remis à zéro */
    CHECK_EQ(chrono_elapsed(), 0);
}

static void test_timer(void)
{
    start_launcher();
    nav_push(&screen_timer);
    /* 1 3 0 → 1:30 */
    key(PLUS_KEY_1);
    key(PLUS_KEY_3);
    key(PLUS_KEY_0);
    key(PLUS_KEY_UP);                          /* + 1 minute : 2:30 */
    key(PLUS_KEY_OK);
    plus_headless_advance(30000);
    launcher_frame();
    key(PLUS_KEY_OK);                          /* pause à 2:00 */
    plus_headless_advance(60000);
    launcher_frame();
    key(PLUS_KEY_OK);                          /* reprise */
    plus_headless_advance(119000);
    launcher_frame();
    CHECK(nav_top() == &screen_timer);
    plus_headless_advance(2000);
    launcher_frame();                          /* 0:00 : alerte */
    unsigned before = plus_headless_present_count();
    for(int i = 0; i < 5; i++) { plus_headless_advance(100); launcher_frame(); }
    CHECK(plus_headless_present_count() - before >= 4);   /* l'écran clignote */
    key(PLUS_KEY_7);                           /* une touche arrête l'alerte */
    key(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
}

static bool near(double a, double b)
{
    double d = a - b;
    if(d < 0) d = -d;
    return d <= 1e-9 * (fabs(b) > 1 ? fabs(b) : 1);
}

static void test_convert_values(void)
{
    /* Catégories : 0 longueur, 1 masse, 2 température, 3 vitesse, 4 durée,
       5 données, 6 énergie (ordre de tools.c). */
    CHECK(near(conv_value(0, 3, 2, 1.5), 1500));           /* km → m */
    CHECK(near(conv_value(0, 6, 3, 1), 1.609344));         /* mile → km */
    CHECK(near(conv_value(1, 4, 2, 1), 0.45359237));       /* livre → kg */
    CHECK(near(conv_value(2, 0, 2, 100), 212));            /* °C → °F */
    CHECK(near(conv_value(2, 2, 0, 32), 0));               /* °F → °C */
    CHECK(near(conv_value(2, 0, 1, 0), 273.15));           /* °C → K */
    CHECK(near(conv_value(3, 1, 0, 36), 10));              /* km/h → m/s */
    CHECK(near(conv_value(4, 3, 2, 1), 24));               /* jour → h */
    CHECK(near(conv_value(5, 2, 1, 1), 1024));             /* Mio → Kio */
    CHECK(near(conv_value(6, 5, 0, 1), 4184));             /* kcal → J */
}

static void test_convert_format(void)
{
    char b[48];
    conv_format(1500, b, sizeof b);        CHECK(!strcmp(b, "1500"));
    conv_format(0.45359237, b, sizeof b);  CHECK(!strcmp(b, "0.45359"));
    conv_format(-3.5, b, sizeof b);        CHECK(!strcmp(b, "-3.5"));
    conv_format(0, b, sizeof b);           CHECK(!strcmp(b, "0"));
    conv_format(212, b, sizeof b);         CHECK(!strcmp(b, "212"));
    conv_format(1234567, b, sizeof b);     CHECK(!strcmp(b, "1.23457 × 10^6"));
    conv_format(1.602176634e-19, b, sizeof b);
    CHECK(!strcmp(b, "1.60218 × 10^-19"));
}

static void test_convert_screen(void)
{
    start_launcher();
    nav_push(&screen_convert);
    key(PLUS_KEY_DEL);                         /* « 1 » → « 0 » */
    key(PLUS_KEY_2);
    key(PLUS_KEY_DOT);
    key(PLUS_KEY_5);                           /* 2.5 */
    key(PLUS_KEY_DOWN);
    key(PLUS_KEY_DOWN);
    key(PLUS_KEY_LEFT);                        /* « vers » change */
    key(PLUS_KEY_OK);                          /* inverse */
    key(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
}

static void test_fs_list_and_files(void)
{
    start_launcher();
    /* Dossier dédié : le dossier des tests contient beaucoup de captures. */
    plus_headless_set_data_dir(PLUS_TEST_DATA "/files");
    plus_fs_remove("ZZ.TXT");
    plus_fs_remove("AA.BIN");
    CHECK(plus_fs_write("ZZ.TXT", "abc", 3));
    CHECK(plus_fs_write("AA.BIN", "1234567", 7));

    plus_fs_entry_t list[64];
    unsigned before = plus_fs_switch_count();
    int n = plus_fs_list(list, 64);
    CHECK_EQ(plus_fs_switch_count() - before, 1);   /* une seule bascule */
    CHECK(n >= 2);
    int a = -1, z = -1;
    for(int i = 0; i < n; i++) {
        if(!strcmp(list[i].name, "AA.BIN")) a = i;
        if(!strcmp(list[i].name, "ZZ.TXT")) z = i;
        if(i > 0) CHECK(strcmp(list[i - 1].name, list[i].name) < 0);   /* trié */
    }
    CHECK(a >= 0 && z > a);
    CHECK_EQ(list[a].size, 7);
    CHECK_EQ(list[z].size, 3);
    CHECK_EQ(plus_fs_list(list, 1), 1);        /* tableau trop petit : pas de débordement */

    /* Explorateur : DEL demande, BACK annule, DEL + OK supprime. */
    nav_push(&screen_files);
    for(int i = 0; i < a; i++) key(PLUS_KEY_DOWN);
    key(PLUS_KEY_DEL);
    CHECK(nav_top() == &screen_confirm);
    key(PLUS_KEY_BACK);
    CHECK(plus_fs_exists("AA.BIN"));
    key(PLUS_KEY_DEL);
    key(PLUS_KEY_OK);
    CHECK(!plus_fs_exists("AA.BIN"));
    CHECK(plus_fs_exists("ZZ.TXT"));
    plus_fs_remove("ZZ.TXT");
    plus_headless_set_data_dir(PLUS_TEST_DATA);
}

static void shot(char const *name)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    golden_take(name);
}

static void test_render_tools(void)
{
    start_launcher();
    key(PLUS_KEY_TAB_PREV);
    key(PLUS_KEY_TAB_PREV);
    shot("tools_tab");

    nav_push(&screen_chrono);
    key(PLUS_KEY_EXE);
    key(PLUS_KEY_OK);
    plus_headless_advance(12340);
    key(PLUS_KEY_EXE);
    plus_headless_advance(9870);
    key(PLUS_KEY_EXE);
    plus_headless_advance(1500);
    key(PLUS_KEY_OK);
    shot("tools_chrono");
    nav_home();

    nav_push(&screen_timer);
    key(PLUS_KEY_EXE);
    key(PLUS_KEY_5);
    key(PLUS_KEY_0);
    key(PLUS_KEY_0);
    key(PLUS_KEY_OK);
    plus_headless_advance(120000);
    key(PLUS_KEY_OK);
    shot("tools_timer");
    nav_home();

    nav_push(&screen_convert);
    key(PLUS_KEY_RIGHT);
    key(PLUS_KEY_RIGHT);                       /* température */
    key(PLUS_KEY_DEL);
    key(PLUS_KEY_3);
    key(PLUS_KEY_7);                           /* 37 °C */
    shot("tools_convert");
    nav_home();

    /* Dossier dédié : la capture ne dépend pas des autres fichiers de test. */
    plus_headless_set_data_dir(PLUS_TEST_DATA "/files");
    plus_fs_write("NOTES.TXT", "abc", 3);
    plus_fs_write("PLUSOS.SAV", "PLSV0123456789ABCDEF", 20);
    static char big[12345];
    plus_fs_write("SNAKE.G3A", big, sizeof big);
    nav_push(&screen_files);
    shot("tools_files");
    nav_home();
    plus_fs_remove("NOTES.TXT");
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("SNAKE.G3A");
    plus_headless_set_data_dir(PLUS_TEST_DATA);
    golden_check();
}

struct test_case const tools_tests[] = {
    { "chrono", test_chrono },
    { "timer", test_timer },
    { "convert_values", test_convert_values },
    { "convert_format", test_convert_format },
    { "convert_screen", test_convert_screen },
    { "fs_list_and_files", test_fs_list_and_files },
    { "render_tools", test_render_tools },
    { NULL, NULL },
};
