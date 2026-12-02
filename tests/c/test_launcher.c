// Tests du lanceur PlusOS : navigation, code secret, réglages, démarrage
// sûr, sauvegardes abîmées, sortie d'urgence et rendu des écrans.
#include <plus/plus.h>
#include <headless.h>
#include <stdio.h>
#include <string.h>
#include "lc.h"
#include "test.h"

static void tap(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static void taps(plus_key_t const *keys, int n)
{
    for(int i = 0; i < n; i++) tap(keys[i]);
}

static void clean_files(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_fs_remove(LC_CFG_FILE);
}

/* Démarre le lanceur sur un stockage vide et passe l'animation. */
static void start(void)
{
    clean_files();
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();
}

static plus_key_t const konami[] = {
    PLUS_KEY_UP, PLUS_KEY_UP, PLUS_KEY_DOWN, PLUS_KEY_DOWN,
    PLUS_KEY_LEFT, PLUS_KEY_RIGHT, PLUS_KEY_LEFT, PLUS_KEY_RIGHT, PLUS_KEY_OK,
};

static void test_boot(void)
{
    clean_files();
    launcher_init(false);
    CHECK(nav_top() == &screen_boot);
    CHECK(launcher_frame());               /* première image */
    plus_headless_advance(200);
    launcher_frame();
    CHECK(nav_top() == &screen_boot);      /* encore en cours */
    plus_headless_advance(700);
    launcher_frame();
    CHECK(nav_top() == &screen_home);      /* moins d'une seconde */
    CHECK_EQ(nav_depth(), 1);

    /* Une touche passe l'animation. */
    launcher_init(false);
    tap(PLUS_KEY_7);
    CHECK(nav_top() == &screen_home);

    /* Animation désactivée : directement l'accueil. */
    settings.boot_anim = 0;
    settings_save();
    launcher_init(false);
    CHECK(nav_top() == &screen_home);
}

static void test_redraw_only_when_needed(void)
{
    start();
    CHECK(launcher_frame() == false);      /* rien n'a changé : pas de dessin */
    tap(PLUS_KEY_RIGHT);
    CHECK(launcher_frame() == true);
    plus_headless_advance(200);           /* fin du glissement de la sélection */
    launcher_frame();
    CHECK(launcher_frame() == false);
}

static void test_categories(void)
{
    start();
    CHECK_EQ(settings.last_cat, CAT_GAMES);
    tap(PLUS_KEY_TAB_NEXT);
    CHECK_EQ(settings.last_cat, CAT_COURSES);
    tap(PLUS_KEY_TAB_PREV);
    tap(PLUS_KEY_TAB_PREV);
    CHECK_EQ(settings.last_cat, CAT_SETTINGS);   /* retour à la fin */
    tap(PLUS_KEY_BACK);
    CHECK_EQ(settings.last_cat, CAT_GAMES);
    tap(PLUS_KEY_SETTINGS);
    CHECK_EQ(settings.last_cat, CAT_SETTINGS);

    lc_app_t const *apps[LC_COURSES_MAX];
    CHECK_EQ(catalog_list(CAT_GAMES, apps, 32), 18);
    CHECK_EQ(catalog_list(CAT_COURSES, apps, LC_COURSES_MAX), lc_course_count);
    CHECK_EQ(catalog_list(CAT_SETTINGS, apps, 16), 5);
    CHECK_EQ(catalog_list(CAT_SETTINGS, apps, 2), 2);   /* tableau trop petit */
}

static void test_home_quit(void)
{
    start();
    tap(PLUS_KEY_TAB_PREV);                  /* Réglages */
    tap(PLUS_KEY_TAB_PREV);                  /* Outils */
    for(int i = 0; i < 4; i++) tap(PLUS_KEY_RIGHT);   /* À propos, la 5e */
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_about);
    tap(PLUS_KEY_HOME);                      /* HOME : retour à l'accueil */
    CHECK(nav_top() == &screen_home);
    CHECK(!launcher_done());
    tap(PLUS_KEY_HOME);                      /* HOME à l'accueil : quitter */
    CHECK(launcher_done());
}

static void test_konami(void)
{
    start();
    taps(konami, 9);
    CHECK(nav_top() == &screen_secret);
    CHECK_EQ(nav_depth(), 2);                /* OK n'a pas ouvert la démo */

    /* Un code faux : OK ouvre l'appli sélectionnée, pas le menu. */
    nav_home();
    static plus_key_t const wrong[] = {
        PLUS_KEY_UP, PLUS_KEY_UP, PLUS_KEY_DOWN, PLUS_KEY_DOWN,
        PLUS_KEY_LEFT, PLUS_KEY_RIGHT, PLUS_KEY_LEFT, PLUS_KEY_LEFT, PLUS_KEY_OK,
    };
    taps(wrong, 9);
    CHECK(nav_top() == &screen_game);   /* Snake, la première tuile */

    /* Des touches parasites avant le code ne gênent pas. */
    nav_home();
    tap(PLUS_KEY_7);
    tap(PLUS_KEY_UP);
    taps(konami, 9);
    CHECK(nav_top() == &screen_secret);
}

static void test_config_parse(void)
{
    struct lc_code c;
    code_default(&c);
    CHECK_EQ(c.len, 9);

    CHECK(config_parse("secret = 1 2 3 4\n", &c));
    CHECK_EQ(c.len, 4);
    CHECK_EQ(c.keys[0], PLUS_KEY_1);
    CHECK_EQ(c.keys[3], PLUS_KEY_4);

    CHECK(config_parse("# commentaire\r\n  Secret=up,down,left,right  # fin\r\n", &c));
    CHECK_EQ(c.len, 4);
    CHECK_EQ(c.keys[2], PLUS_KEY_LEFT);

    /* Refusés : le code précédent est gardé. */
    CHECK(!config_parse("secret = UP DOWN\n", &c));               /* trop court */
    CHECK(!config_parse("secret = UP HOME DOWN LEFT\n", &c));     /* réservée */
    CHECK(!config_parse("secret = UP AC DOWN LEFT\n", &c));
    CHECK(!config_parse("secret = UP BOOM DOWN LEFT\n", &c));     /* inconnue */
    CHECK(!config_parse("secret = 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7\n", &c));
    CHECK(!config_parse("# secret = 1 2 3 4\n", &c));
    CHECK(!config_parse("secrets = 1 2 3 4\n", &c));
    CHECK(!config_parse("", &c));
    CHECK_EQ(c.len, 4);
    CHECK_EQ(c.keys[0], PLUS_KEY_UP);

    /* Fin de liste en plein code */
    plus_key_t h1[] = { PLUS_KEY_7, PLUS_KEY_UP, PLUS_KEY_DOWN, PLUS_KEY_LEFT, PLUS_KEY_RIGHT };
    CHECK(code_matches(&c, h1, 5));
    CHECK(!code_matches(&c, h1, 4));
    CHECK(!code_matches(&c, h1, 0));
}

static void test_config_hide(void)
{
    char out[LC_HIDE_MAX];
    CHECK_EQ(config_parse_hide("secret = 1 2 3 4\nHide = snake, g2048 # fin\r\n", out, sizeof out), 2);
    CHECK(!strcmp(out, " SNAKE G2048 "));
    CHECK_EQ(config_parse_hide("# hide = snake\nhider = mines\n", out, sizeof out), 0);
    CHECK(!strcmp(out, " "));
    /* Liste trop longue : coupée proprement. */
    CHECK_EQ(config_parse_hide("hide = aaaa bbbb cccc\n", out, 12), 2);
    CHECK(!strcmp(out, " AAAA BBBB "));

    /* Le catalogue saute les jeux masqués. */
    lc_app_t const *list[32];
    int before = catalog_list(CAT_GAMES, list, 32);
    config_parse_hide("hide = SNAKE caisses inconnu", hidden_games, sizeof hidden_games);
    CHECK(config_hidden("SNAKE"));
    CHECK(config_hidden("CAISSES"));
    CHECK(!config_hidden("SNAK"));
    CHECK_EQ(catalog_list(CAT_GAMES, list, 32), before - 2);
    for(int i = 0; i < before - 2; i++)
        CHECK(list[i]->game != &game_snake && list[i]->game != &game_caisses);
    hidden_games[0] = 0;
    CHECK_EQ(catalog_list(CAT_GAMES, list, 32), before);
}

static void test_config_file(void)
{
    clean_files();
    char const cfg[] = "secret = 1 2 3 4\n";
    CHECK(plus_fs_write(LC_CFG_FILE, cfg, sizeof cfg - 1));
    launcher_init(false);
    plus_headless_advance(1000);
    launcher_frame();

    taps(konami, 9);                         /* l'ancien code ne marche plus */
    CHECK(nav_top() != &screen_secret);
    nav_home();
    static plus_key_t const code[] = { PLUS_KEY_1, PLUS_KEY_2, PLUS_KEY_3, PLUS_KEY_4 };
    taps(code, 4);
    CHECK(nav_top() == &screen_secret);

    /* Fichier invalide : code par défaut. */
    char const bad[] = "secret = 1 HOME 3 4\n";
    CHECK(plus_fs_write(LC_CFG_FILE, bad, sizeof bad - 1));
    config_load();
    CHECK_EQ(secret_code.len, 9);
    plus_fs_remove(LC_CFG_FILE);
}

static void test_code_screen(void)
{
    start();
    tap(PLUS_KEY_SETTINGS);
    for(int i = 0; i < 3; i++) tap(PLUS_KEY_RIGHT);   /* tuile Code */
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_code);

    tap(PLUS_KEY_UP);
    tap(PLUS_KEY_DOWN);
    tap(PLUS_KEY_EXE);                       /* faux : on reste */
    CHECK(nav_top() == &screen_code);

    /* DEL efface la dernière touche. */
    tap(PLUS_KEY_UP);
    tap(PLUS_KEY_7);
    tap(PLUS_KEY_DEL);
    taps(konami + 1, 8);
    CHECK(nav_top() == &screen_secret);
    CHECK_EQ(nav_depth(), 2);                /* l'écran Code a été remplacé */

    nav_home();
    tap(PLUS_KEY_OK);
    tap(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
}

static void test_settings_persist(void)
{
    start();
    tap(PLUS_KEY_SETTINGS);
    tap(PLUS_KEY_OK);                        /* Langue */
    CHECK_EQ(settings.lang, PLUS_LANG_EN);
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_EN);
    tap(PLUS_KEY_RIGHT);
    tap(PLUS_KEY_OK);                        /* Thème : Sombre */
    CHECK_EQ(settings.theme, 1);
    tap(PLUS_KEY_RIGHT);
    tap(PLUS_KEY_OK);                        /* Animation : non */
    CHECK_EQ(settings.boot_anim, 0);

    /* Redémarrage : tout est relu depuis PLUSOS.SAV. */
    plus_init();
    plus_i18n_set_lang(PLUS_LANG_FR);
    launcher_init(false);
    CHECK_EQ(settings.lang, PLUS_LANG_EN);
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_EN);
    CHECK_EQ(settings.theme, 1);
    CHECK(plus_ui_theme() == &theme_get(1)->colors);
    CHECK_EQ(settings.boot_anim, 0);
    CHECK(nav_top() == &screen_home);
    CHECK_EQ(settings.last_cat, CAT_SETTINGS);
}

static void test_last_category_saved_on_quit(void)
{
    clean_files();
    plus_headless_tap(PLUS_KEY_7);           /* passe l'animation */
    plus_headless_tap(PLUS_KEY_TAB_NEXT);
    plus_headless_tap(PLUS_KEY_TAB_NEXT);
    plus_headless_tap(PLUS_KEY_HOME);
    launcher_run(false);
    CHECK(launcher_done());
    CHECK(plus_fs_exists("PLUSOS.SAV"));

    plus_save_load();
    settings_load();
    CHECK_EQ(settings.last_cat, CAT_TOOLS);

    /* Rien n'a changé : pas d'écriture au départ. */
    clean_files();
    plus_headless_tap(PLUS_KEY_7);
    plus_headless_tap(PLUS_KEY_HOME);
    launcher_run(false);
    CHECK(!plus_fs_exists("PLUSOS.SAV"));
}

static void test_emergency_writes_nothing(void)
{
    clean_files();
    plus_headless_tap(PLUS_KEY_7);
    plus_headless_tap(PLUS_KEY_TAB_NEXT);    /* réglage modifié en mémoire */
    plus_headless_push_key(PLUS_KEY_SHIFT, true);
    plus_headless_push_key(PLUS_KEY_ALPHA, true);
    plus_headless_push_key(PLUS_KEY_AC, true);
    launcher_run(false);
    CHECK(plus_emergency_requested());
    CHECK(!plus_fs_exists("PLUSOS.SAV"));
    CHECK(!plus_fs_exists("PLUSOS.TMP"));
}

static void test_safe_boot(void)
{
    clean_files();
    /* Réglages modifiés et sauvegarde d'un jeu. */
    plus_save_load();
    settings_defaults(&settings);
    settings.lang = PLUS_LANG_EN;
    settings.theme = 2;
    settings.dev_mode = 1;
    int32_t score = 1234;
    CHECK(plus_save_put("GAME1", 1, &score, sizeof score));
    CHECK(settings_save());

    /* DEL maintenue au lancement. */
    plus_init();
    plus_headless_push_key(PLUS_KEY_DEL, true);
    bool safe = plus_input_held(PLUS_KEY_DEL);
    CHECK(safe);
    launcher_init(safe);
    CHECK_EQ(settings.lang, PLUS_LANG_FR);
    CHECK_EQ(settings.theme, 0);
    CHECK_EQ(settings.dev_mode, 0);

    /* Le jeu garde sa sauvegarde, sur disque aussi. */
    plus_save_load();
    int32_t back = 0;
    CHECK_EQ(plus_save_get("GAME1", &back, sizeof back, NULL), (long)sizeof back);
    CHECK_EQ(back, 1234);

    /* Animation, puis le message du démarrage sûr. */
    CHECK(nav_top() == &screen_boot);
    plus_headless_advance(1000);
    launcher_frame();
    CHECK(nav_top() == &screen_message);
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_home);
}

/* Écrit PLUSOS.SAV avec deux sections, puis abîme les données de GAME1. */
static void write_damaged_save(void)
{
    clean_files();
    plus_save_load();
    uint8_t a[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }, b[4] = { 9, 9, 9, 9 };
    CHECK(plus_save_put("GAME1", 1, a, sizeof a));
    CHECK(plus_save_put("GAME2", 1, b, sizeof b));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);

    uint8_t file[256];
    long n = plus_fs_read("PLUSOS.SAV", file, sizeof file);
    CHECK(n > 0);
    /* Données de la première section : après l'en-tête et la table. */
    file[16 + 2 * 24] ^= 0xff;
    CHECK(plus_fs_write("PLUSOS.SAV", file, (size_t)n));
}

static void test_damaged_save(void)
{
    write_damaged_save();
    launcher_init(false);
    CHECK_EQ(lc_save_status, PLUS_SAVE_PARTIAL);
    CHECK(plus_save_is_corrupt("GAME1"));
    plus_headless_advance(1000);
    launcher_frame();
    CHECK(nav_top() == &screen_message);
    tap(PLUS_KEY_OK);

    /* Réglages > Sauvegardes : effacer seulement GAME1. */
    tap(PLUS_KEY_SETTINGS);
    for(int i = 0; i < 4; i++) tap(PLUS_KEY_RIGHT);
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_saves);
    CHECK_EQ(plus_save_count(), 2);
    tap(PLUS_KEY_OK);                        /* GAME1 */
    CHECK(nav_top() == &screen_confirm);
    tap(PLUS_KEY_BACK);                      /* non */
    CHECK(nav_top() == &screen_saves);
    CHECK_EQ(plus_save_count(), 2);
    tap(PLUS_KEY_OK);
    tap(PLUS_KEY_OK);                        /* oui */
    CHECK(nav_top() == &screen_saves);
    CHECK_EQ(plus_save_count(), 1);
    CHECK(!strcmp(plus_save_id(0), "GAME2"));

    /* Sur disque : le fichier est de nouveau valide. */
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);
    uint8_t b[4];
    CHECK_EQ(plus_save_get("GAME2", b, sizeof b, NULL), 4);
}

static void test_secret_menu(void)
{
    start();
    lc_app_t const *apps[32];
    CHECK_EQ(catalog_list(CAT_GAMES, apps, 32), 18);
    CHECK_EQ(theme_cycle(2, +1), 0);         /* thèmes cachés exclus */
    CHECK(!theme_available(3));

    lc_open_secret();
    tap(PLUS_KEY_OK);                        /* mode développeur */
    CHECK_EQ(settings.dev_mode, 1);
    tap(PLUS_KEY_DOWN);
    tap(PLUS_KEY_DOWN);
    tap(PLUS_KEY_RIGHT);                     /* jeux bonus */
    CHECK(settings.unlocked & LC_UNLOCK_BONUS);
    CHECK_EQ(catalog_list(CAT_GAMES, apps, 32), 19);
    tap(PLUS_KEY_DOWN);
    tap(PLUS_KEY_OK);                        /* thèmes cachés */
    CHECK(settings.unlocked & LC_UNLOCK_THEMES);
    CHECK_EQ(theme_cycle(2, +1), 3);
    CHECK_EQ(theme_cycle(0, -1), 4);

    /* Choisir un thème caché, puis le reverrouiller : retour au thème 0. */
    settings.theme = 4;
    settings_apply();
    tap(PLUS_KEY_OK);
    CHECK(!(settings.unlocked & LC_UNLOCK_THEMES));
    CHECK_EQ(settings.theme, 0);

    /* Les déblocages sont sauvegardés. */
    launcher_init(false);
    CHECK(settings.unlocked & LC_UNLOCK_BONUS);
    CHECK_EQ(settings.dev_mode, 1);

    /* Thème caché enregistré mais verrouillé : refusé au chargement. */
    settings.theme = 3;
    settings.unlocked = 0;
    settings_save();
    settings_load();
    CHECK_EQ(settings.theme, 0);
}

static void test_keytest_raw_keys(void)
{
    start();
    lc_open_secret();
    for(int i = 0; i < 4; i++) tap(PLUS_KEY_DOWN);
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_keytest);
    tap(PLUS_KEY_HOME);                      /* testée, pas de sortie */
    CHECK(nav_top() == &screen_keytest);
    tap(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_keytest);
    tap(PLUS_KEY_7);                         /* annule le premier BACK */
    tap(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_keytest);
    tap(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_secret);
}

static void test_demo_keeps_language(void)
{
    start();
    for(int i = 0; i < 17; i++) tap(PLUS_KEY_RIGHT);
    tap(PLUS_KEY_OK);                        /* Démo SDK */
    CHECK(nav_top() == &screen_demo);
    tap(PLUS_KEY_OK);                        /* la démo passe en anglais */
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_EN);
    tap(PLUS_KEY_HOME);
    CHECK(nav_top() == &screen_home);
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_FR);   /* rétablie en sortant */
}

static void test_stars(void)
{
    start();
    settings.unlocked = LC_UNLOCK_BONUS;
    for(int i = 0; i < 18; i++) tap(PLUS_KEY_RIGHT);  /* Étoiles, la 19e (page 2) */
    tap(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_stars);
    unsigned before = plus_headless_present_count();
    for(int i = 0; i < 10; i++) {
        plus_headless_advance(40);
        launcher_frame();
    }
    CHECK_EQ(plus_headless_present_count() - before, 10);   /* animé */
    tap(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
}

/* --- Rendu des écrans --- */

static void shot(char const *name)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    golden_take(name);
}

static void test_render_screens(void)
{
    start();
    shot("lc_home");

    tap(PLUS_KEY_SETTINGS);
    tap(PLUS_KEY_RIGHT);
    shot("lc_settings");

    tap(PLUS_KEY_OK);                        /* thème Sombre */
    tap(PLUS_KEY_LEFT);
    tap(PLUS_KEY_OK);                        /* anglais */
    shot("lc_settings_dark_en");
    tap(PLUS_KEY_OK);                        /* retour au français */
    tap(PLUS_KEY_RIGHT);
    tap(PLUS_KEY_OK);                        /* thème Rétro */
    tap(PLUS_KEY_TAB_NEXT);                  /* Jeux */
    shot("lc_home_retro");
    tap(PLUS_KEY_TAB_NEXT);
    shot("lc_courses_empty");

    nav_home();
    settings.theme = 0;
    settings_apply();
    lc_open_secret();
    shot("lc_secret");

    tap(PLUS_KEY_OK);                        /* mode développeur */
    tap(PLUS_KEY_BACK);
    shot("lc_home_dev");
    settings.dev_mode = 0;

    nav_push(&screen_about);
    shot("lc_about");
    nav_home();

    nav_push(&screen_code);
    tap(PLUS_KEY_UP);
    tap(PLUS_KEY_UP);
    tap(PLUS_KEY_EXE);
    shot("lc_code_wrong");
    nav_home();

    nav_push(&screen_keytest);
    plus_event_t ev = { PLUS_EV_DOWN, PLUS_KEY_SHIFT, 0 };
    launcher_event(&ev);
    ev.key = PLUS_KEY_7;
    launcher_event(&ev);
    shot("lc_keytest");
    nav_home();

    nav_push(&screen_screentest);
    shot("lc_screentest_edges");
    tap(PLUS_KEY_RIGHT);
    shot("lc_screentest_colors");
    nav_home();

    lc_message("Titre", "Un message assez long pour passer à la ligne dans "
        "la boîte de dialogue, avec des accents : é è à ç.");
    shot("lc_message");
    tap(PLUS_KEY_OK);

    write_damaged_save();
    launcher_init(false);
    tap(PLUS_KEY_OK);                        /* passe l'animation */
    tap(PLUS_KEY_OK);                        /* message */
    nav_push(&screen_saves);
    shot("lc_saves");

    launcher_init(false);
    shot("lc_boot_start");
    plus_headless_advance(500);
    shot("lc_boot_late");

    golden_check();
}

struct test_case const launcher_tests[] = {
    { "boot", test_boot },
    { "redraw_only_when_needed", test_redraw_only_when_needed },
    { "categories", test_categories },
    { "home_quit", test_home_quit },
    { "konami", test_konami },
    { "config_parse", test_config_parse },
    { "config_hide", test_config_hide },
    { "config_file", test_config_file },
    { "code_screen", test_code_screen },
    { "settings_persist", test_settings_persist },
    { "last_category_saved_on_quit", test_last_category_saved_on_quit },
    { "emergency_writes_nothing", test_emergency_writes_nothing },
    { "safe_boot", test_safe_boot },
    { "damaged_save", test_damaged_save },
    { "secret_menu", test_secret_menu },
    { "keytest_raw_keys", test_keytest_raw_keys },
    { "demo_keeps_language", test_demo_keeps_language },
    { "stars", test_stars },
    { "render_screens", test_render_screens },
    { NULL, NULL },
};
