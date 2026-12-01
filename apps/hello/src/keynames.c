// Hello Math+ : noms lisibles des codes de touche gint.
// Source : include/gint/keycodes.h du fork gint épinglé (tools/toolchain.env).
#include <gint/keycodes.h>
#include <stddef.h>
#include "hello.h"

struct key_name { int code; char const *name; };

/* Noms propres à la Graph Math+ / fx-CG100 (prioritaires sur ce modèle). */
static struct key_name const names_cg100[] = {
    { KEY_ON, "ON" },           { KEY_HOME, "HOME" },
    { KEY_PREVTAB, "TAB<" },    { KEY_NEXTTAB, "TAB>" },
    { KEY_PAGEUP, "PAGE UP" },  { KEY_PAGEDOWN, "PAGE DOWN" },
    { KEY_SETTINGS, "SETTINGS" },{ KEY_BACK, "BACK" },
    { KEY_OK, "OK" },           { KEY_CATALOG, "CATALOG" },
    { KEY_TOOLS, "TOOLS" },     { KEY_VARS, "VARIABLE" },
    { KEY_FORMAT, "FORMAT" },   { KEY_SQRT, "SQRT" },
    { KEY_EXPFUN, "e^x" },
    { 0, NULL },
};

/* Noms communs à la gamme CG (Graph 90+E). */
static struct key_name const names_common[] = {
    { KEY_F1, "F1" }, { KEY_F2, "F2" }, { KEY_F3, "F3" },
    { KEY_F4, "F4" }, { KEY_F5, "F5" }, { KEY_F6, "F6" },
    { KEY_SHIFT, "SHIFT" }, { KEY_OPTN, "OPTN" }, { KEY_VARS, "VARS" },
    { KEY_MENU, "MENU" }, { KEY_LEFT, "LEFT" }, { KEY_UP, "UP" },
    { KEY_ALPHA, "ALPHA" }, { KEY_SQUARE, "x^2" }, { KEY_POWER, "^" },
    { KEY_EXIT, "EXIT" }, { KEY_DOWN, "DOWN" }, { KEY_RIGHT, "RIGHT" },
    { KEY_XOT, "X,O,T" }, { KEY_LOG, "log" }, { KEY_LN, "ln" },
    { KEY_SIN, "sin" }, { KEY_COS, "cos" }, { KEY_TAN, "tan" },
    { KEY_FRAC, "FRAC" }, { KEY_FD, "S<>D" }, { KEY_LEFTP, "(" },
    { KEY_RIGHTP, ")" }, { KEY_COMMA, "," }, { KEY_ARROW, "->" },
    { KEY_7, "7" }, { KEY_8, "8" }, { KEY_9, "9" }, { KEY_DEL, "DEL" },
    { KEY_4, "4" }, { KEY_5, "5" }, { KEY_6, "6" },
    { KEY_MUL, "x" }, { KEY_DIV, "/" },
    { KEY_1, "1" }, { KEY_2, "2" }, { KEY_3, "3" },
    { KEY_ADD, "+" }, { KEY_SUB, "-" },
    { KEY_0, "0" }, { KEY_DOT, "." }, { KEY_EXP, "x10^x" },
    { KEY_NEG, "(-)" }, { KEY_EXE, "EXE" }, { KEY_ACON, "AC/ON" },
    { 0, NULL },
};

static char const *lookup(struct key_name const *t, int code)
{
    for(; t->name; t++)
        if(t->code == code) return t->name;
    return NULL;
}

char const *key_name(int keycode, bool cg100)
{
    char const *n = NULL;
    if(cg100) n = lookup(names_cg100, keycode);
    if(!n) n = lookup(names_common, keycode);
    return n ? n : "?";
}
