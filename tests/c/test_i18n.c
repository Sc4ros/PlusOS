// Tests des traductions.
#include <plus/plus.h>
#include <string.h>
#include "font.h"
#include "test.h"

static void test_switch(void)
{
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_FR);
    CHECK(!strcmp(plus_tr(PLUS_STR_BACK), "Retour"));
    plus_i18n_set_lang(PLUS_LANG_EN);
    CHECK(!strcmp(plus_tr(PLUS_STR_BACK), "Back"));
    CHECK(!strcmp(PLUS_TR("Bonjour", "Hello"), "Hello"));
    plus_i18n_set_lang((plus_lang_t)42);     /* ignoré */
    CHECK_EQ(plus_i18n_lang(), PLUS_LANG_EN);
    plus_i18n_set_lang(PLUS_LANG_FR);
    CHECK(!strcmp(PLUS_TR("Bonjour", "Hello"), "Bonjour"));
    CHECK(!strcmp(plus_i18n_code(PLUS_LANG_EN), "en"));
}

static void test_fallbacks(void)
{
    plus_i18n_set_lang(PLUS_LANG_EN);
    CHECK(!strcmp(plus_i18n_pick("seulement fr", NULL), "seulement fr"));
    CHECK(!strcmp(plus_i18n_pick(NULL, NULL), "?"));
    CHECK(!strcmp(plus_tr(PLUS_STR_COUNT), "?"));
    CHECK(!strcmp(plus_tr((plus_str_t)-1), "?"));
}

static void test_all_strings(void)
{
    /* Chaque chaîne existe dans les deux langues, et tous ses caractères
       sont dans la police (pas de '?' à l'écran). */
    for(int lang = 0; lang < PLUS_LANG_COUNT; lang++) {
        plus_i18n_set_lang((plus_lang_t)lang);
        for(int id = 0; id < PLUS_STR_COUNT; id++) {
            char const *s = plus_tr((plus_str_t)id);
            CHECK(s && *s);
            while(s && *s) {
                uint32_t c = utf8_next(&s);
                if(!font_has_glyph(c)) {
                    printf("  caractère U+%04X absent de la police (chaîne %d)\n",
                        (unsigned)c, id);
                    CHECK(false);
                }
            }
        }
    }
}

struct test_case const i18n_tests[] = {
    { "switch", test_switch },
    { "fallbacks", test_fallbacks },
    { "all_strings", test_all_strings },
    { NULL, NULL },
};
