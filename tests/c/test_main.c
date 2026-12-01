// Lance tous les tests du SDK. Code de sortie 0 si tout passe.
//   plus_tests            tous les tests
//   plus_tests save       seulement les groupes dont le nom contient "save"
#include <plus/plus.h>
#include <headless.h>
#include <string.h>
#include "test.h"

int test_failures = 0;
int test_checks = 0;

void test_reset(void)
{
    plus_init();
    plus_headless_set_data_dir(PLUS_TEST_DATA);
    plus_headless_set_idle_limit(60u * 1000u);
    plus_i18n_set_lang(PLUS_LANG_FR);
    plus_save_set_file("PLUSOS.SAV");
    plus_save_reset_all();
}

static struct { char const *group; struct test_case const *cases; } const groups[] = {
    { "gfx", gfx_tests },
    { "input", input_tests },
    { "save", save_tests },
    { "i18n", i18n_tests },
    { "render", render_tests },
    { "ui", ui_tests },
    { "launcher", launcher_tests },
    { "games", games_tests },
    { "courses", courses_tests },
    { "tools", tools_tests },
    { "3d", threed_tests },
    { "more", more_tests },
};

int main(int argc, char **argv)
{
    char const *filter = argc > 1 ? argv[1] : NULL;
    char const *only = argc > 2 ? argv[2] : NULL;   /* nom d'un test précis */
    int ran = 0;

    for(size_t g = 0; g < sizeof groups / sizeof *groups; g++) {
        if(filter && !strstr(groups[g].group, filter)) continue;
        for(struct test_case const *t = groups[g].cases; t->name; t++) {
            if(only && strcmp(t->name, only)) continue;
            int before = test_failures;
            test_reset();
            t->fn();
            printf("[%s] %s.%s\n", test_failures == before ? " ok " : "FAIL",
                groups[g].group, t->name);
            fflush(stdout);   /* utile si un test se bloque */
            ran++;
        }
    }
    plus_quit();

    printf("\n%d tests, %d vérifications, %d échecs\n", ran, test_checks, test_failures);
    return test_failures ? 1 : 0;
}
