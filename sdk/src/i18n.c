// PlusSDK : traductions.
#include <plus/i18n.h>

static plus_lang_t current = PLUS_LANG_FR;

static char const *const table[PLUS_STR_COUNT][PLUS_LANG_COUNT] = {
#define PLUS_STR_ROW(id, fr, en) { fr, en },
    PLUS_STRINGS(PLUS_STR_ROW)
#undef PLUS_STR_ROW
};

void plus_i18n_set_lang(plus_lang_t lang)
{
    /* Comparaison sur int : GCC peut rendre l'enum non signée. */
    int l = (int)lang;
    if(l >= 0 && l < PLUS_LANG_COUNT) current = lang;
}

plus_lang_t plus_i18n_lang(void)
{
    return current;
}

char const *plus_i18n_code(plus_lang_t lang)
{
    switch(lang) {
    case PLUS_LANG_FR: return "fr";
    case PLUS_LANG_EN: return "en";
    default: return "?";
    }
}

char const *plus_tr(plus_str_t id)
{
    int i = (int)id;
    if(i < 0 || i >= PLUS_STR_COUNT) return "?";
    return table[id][current];
}

char const *plus_i18n_pick(char const *fr, char const *en)
{
    char const *s = (current == PLUS_LANG_EN) ? en : fr;
    if(!s) s = fr ? fr : en;
    return s ? s : "?";
}
