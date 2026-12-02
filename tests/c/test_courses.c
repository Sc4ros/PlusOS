// Tests des cours : formules, mise en page des fiches, lecteur, progression,
// et transitions d'écran.
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "lc.h"
#include "pmd.h"
#include "test.h"

static struct pmd_metrics math(char const *s)
{
    return pmd_math(s, s + strlen(s), 0, 0, 0, false);
}

static void test_math_metrics(void)
{
    struct pmd_metrics x = math("x");
    CHECK_EQ(x.w, PLUS_FONT_W);
    struct pmd_metrics f = math("\\frac{1}{2}");
    CHECK(f.asc > x.asc);                   /* une fraction est plus haute */
    CHECK(f.desc > x.desc);
    struct pmd_metrics big = math("\\frac{1+2+3}{4}");
    CHECK(big.w > f.w);                     /* elle s'élargit avec son contenu */
    struct pmd_metrics s = math("\\sqrt{x}");
    CHECK(s.w > x.w);
    CHECK(s.asc > x.asc);
    struct pmd_metrics p = math("x^{2}");
    CHECK(p.asc > x.asc);                   /* l'exposant monte */
    CHECK(p.w < 2 * PLUS_FONT_W + 2);       /* petite police pour l'exposant */
    struct pmd_metrics u = math("u_{n}");
    CHECK(u.desc > x.desc);                 /* l'indice descend */
    struct pmd_metrics b = math("\\binom{n}{k}");
    CHECK(b.asc > x.asc && b.desc > x.desc);
    /* Les espaces sont ignorés, sauf « \ ». */
    CHECK_EQ(math("a b").w, math("ab").w);
    CHECK(math("a\\ b").w > math("ab").w);
    /* Un opérateur prend un peu d'air. */
    CHECK(math("=").w > PLUS_FONT_W);
}

static void test_check_reports_problems(void)
{
    char err[96];
    CHECK_EQ(pmd_check("# Titre\n## A\nTexte $x^{2}$ et $\\frac{1}{2}$.\n", err, sizeof err), 0);
    CHECK(pmd_check("Texte $x$ et $y.\n", err, sizeof err) > 0);
    CHECK(strstr(err, "ligne 1") != NULL);
    CHECK(pmd_check("ok\n$\\inconnu{x}$\n", err, sizeof err) > 0);
    CHECK(strstr(err, "inconnu") != NULL);
    CHECK(pmd_check("Un niño\n", err, sizeof err) > 0);   /* ñ absent de la police */
}

static void test_all_courses_valid(void)
{
    CHECK(lc_course_count >= 4);
    static struct pmd_doc doc;
    for(int i = 0; i < lc_course_count; i++) {
        char err[96];
        int n = pmd_check(lc_courses[i].text, err, sizeof err);
        if(n) printf("  %s : %s\n", lc_courses[i].id, err);
        CHECK_EQ(n, 0);
        pmd_layout(&doc, lc_courses[i].text, 340);
        CHECK(!strcmp(doc.title, lc_courses[i].title));
        CHECK(doc.section_count >= 3);
        CHECK(doc.height > 216);              /* plus d'un écran : il faut défiler */
        CHECK(doc.count < PMD_MAX_LINES);
        /* Les lignes se suivent sans se chevaucher. */
        for(int k = 1; k < doc.count; k++)
            CHECK_EQ(doc.lines[k].y, doc.lines[k - 1].y + doc.lines[k - 1].h);
    }
}

static void test_wrap(void)
{
    static struct pmd_doc doc;
    pmd_layout(&doc, "Un paragraphe assez long pour tenir sur plusieurs lignes "
        "quand la largeur est petite, avec du **texte en gras qui continue sur "
        "la ligne suivante** et une formule $\\frac{a}{b}$ au milieu.", 120);
    CHECK(doc.count >= 4);
    bool bold_line = false;
    for(int k = 0; k < doc.count; k++) {
        CHECK(doc.lines[k].len > 0);
        if(doc.lines[k].bold) bold_line = true;
    }
    CHECK(bold_line);                         /* le gras continue après la coupure */
    /* Un mot plus large que la ligne reste entier, sans boucle infinie. */
    pmd_layout(&doc, "anticonstitutionnellement", 30);
    CHECK_EQ(doc.count, 1);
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

static void key(plus_key_t k)
{
    plus_event_t ev = { PLUS_EV_DOWN, k, 0 };
    launcher_event(&ev);
    ev.type = PLUS_EV_UP;
    launcher_event(&ev);
}

static void frames(int n)
{
    for(int i = 0; i < n; i++) {
        plus_headless_advance(33);
        launcher_frame();
    }
}

static void test_reader_and_progress(void)
{
    start_launcher();
    key(PLUS_KEY_TAB_NEXT);                   /* Cours */
    lc_app_t const *apps[LC_COURSES_MAX];
    CHECK_EQ(catalog_list(CAT_COURSES, apps, LC_COURSES_MAX), lc_course_count);
    CHECK(!strcmp(apps[0]->value(), "3e · Nouveau"));   /* les fiches de 3e d'abord */
    key(PLUS_KEY_OK);
    CHECK(nav_top() == &screen_course);

    /* Défilement en douceur : la cible est atteinte en quelques images. */
    for(int i = 0; i < 6; i++) key(PLUS_KEY_DOWN);
    frames(20);
    key(PLUS_KEY_RIGHT);                      /* section suivante */
    frames(20);
    key(PLUS_KEY_BACK);
    CHECK(nav_top() == &screen_home);
    int p = lc_course_progress(0);
    CHECK(p > 0 && p < 100);
    CHECK(strstr(apps[0]->value(), "%") != NULL);

    /* La position est retrouvée après un redémarrage. */
    launcher_init(false);
    CHECK_EQ(lc_course_progress(0), p);
    lc_open_course(0);
    CHECK(nav_top() == &screen_course);

    /* Sommaire : OK ouvre, choisir la dernière section, OK y va. */
    key(PLUS_KEY_OK);
    key(PLUS_KEY_PAGE_DOWN);
    key(PLUS_KEY_PAGE_DOWN);
    key(PLUS_KEY_OK);
    frames(30);
    key(PLUS_KEY_PAGE_DOWN);
    key(PLUS_KEY_PAGE_DOWN);
    key(PLUS_KEY_PAGE_DOWN);
    frames(30);
    key(PLUS_KEY_BACK);
    CHECK_EQ(lc_course_progress(0), 100);
    CHECK(!strcmp(apps[0]->value(), "3e · Terminé"));
}

static void test_transitions(void)
{
    start_launcher();
    unsigned before = plus_headless_present_count();
    key(PLUS_KEY_SETTINGS);
    key(PLUS_KEY_LEFT);
    lc_settle();
    launcher_frame();
    /* Ouvrir un écran lance une transition de quelques images. */
    lc_open_secret();
    for(int i = 0; i < 12; i++) { plus_headless_advance(20); launcher_frame(); }
    unsigned during = plus_headless_present_count() - before;
    CHECK(during >= 8);
    CHECK(!launcher_frame());                 /* puis plus rien à dessiner */

    /* Sans animations : pas de transition. */
    settings.boot_anim = 0;
    before = plus_headless_present_count();
    key(PLUS_KEY_BACK);
    for(int i = 0; i < 12; i++) { plus_headless_advance(20); launcher_frame(); }
    CHECK(plus_headless_present_count() - before <= 2);
    settings.boot_anim = 1;
}

static void shot(char const *name)
{
    lc_settle();
    nav_dirty();
    launcher_frame();
    golden_take(name);
}

static int course_index(char const *id)
{
    for(int i = 0; i < lc_course_count; i++)
        if(!strcmp(lc_courses[i].id, id)) return i;
    return -1;
}

static void test_render_courses(void)
{
    start_launcher();
    key(PLUS_KEY_TAB_NEXT);
    shot("course_tab");
    /* Quelques fiches représentatives (toutes sont vérifiées par
       all_courses_valid) : une par niveau, et les formules variées. */
    static char const *const ids[] = {
        "derivees", "suites", "probabilites", "newton", "pythagore_thales", "trigo_3e",
        "second_degre", "vecteurs", "mole",
    };
    for(size_t k = 0; k < sizeof ids / sizeof *ids; k++) {
        int i = course_index(ids[k]);
        CHECK(i >= 0);
        if(i < 0) continue;
        lc_open_course(i);
        char name[32];
        snprintf(name, sizeof name, "course_%s", lc_courses[i].id);
        shot(name);
        /* Une page plus bas : formules et encadrés */
        key(PLUS_KEY_PAGE_DOWN);
        snprintf(name, sizeof name, "course_%s_p2", lc_courses[i].id);
        shot(name);
        nav_home();
    }
    lc_open_course(course_index("probabilites"));
    key(PLUS_KEY_OK);
    shot("course_toc");
    nav_home();

    /* Une image au milieu d'une transition */
    lc_settle();
    launcher_frame();
    lc_open_secret();
    plus_headless_advance(50);
    nav_dirty();
    launcher_frame();
    golden_take("transition_mid");
    golden_check();
}

struct test_case const courses_tests[] = {
    { "math_metrics", test_math_metrics },
    { "check_reports_problems", test_check_reports_problems },
    { "all_courses_valid", test_all_courses_valid },
    { "wrap", test_wrap },
    { "reader_and_progress", test_reader_and_progress },
    { "transitions", test_transitions },
    { "render_courses", test_render_courses },
    { NULL, NULL },
};
