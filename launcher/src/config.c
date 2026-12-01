// Lanceur PlusOS : réglages (section LAUNCHER de PLUSOS.SAV) et code secret
// (fichier texte PLUSOS.CFG, facultatif).
#include "lc.h"
#include <ctype.h>
#include <string.h>

struct lc_settings settings;
struct lc_code secret_code;

/* Dernier état lu ou écrit, pour éviter des écritures inutiles. */
static uint8_t stored[8];

#define SETTINGS_BYTES 8

static void encode(struct lc_settings const *s, uint8_t *b)
{
    memset(b, 0, SETTINGS_BYTES);
    b[0] = s->lang;
    b[1] = s->theme;
    b[2] = s->boot_anim;
    b[3] = s->dev_mode;
    b[4] = s->unlocked;
    b[5] = s->last_cat;
}

void settings_defaults(struct lc_settings *s)
{
    memset(s, 0, sizeof *s);
    s->lang = PLUS_LANG_FR;
    s->theme = 0;
    s->boot_anim = 1;
    s->dev_mode = 0;
    s->unlocked = 0;
    s->last_cat = CAT_GAMES;
}

void settings_load(void)
{
    settings_defaults(&settings);
    uint8_t b[SETTINGS_BYTES];
    uint16_t version = 0;
    long n = plus_save_get(LC_SAVE_ID, b, sizeof b, &version);

    if(n >= 6 && version == LC_SAVE_VERSION) {
        /* Chaque valeur est vérifiée : une valeur hors limites garde le
           réglage par défaut. */
        if(b[0] < PLUS_LANG_COUNT) settings.lang = b[0];
        settings.unlocked = b[4] & (LC_UNLOCK_THEMES | LC_UNLOCK_BONUS);
        if(b[1] < theme_count()) settings.theme = b[1];
        if(!theme_available(settings.theme)) settings.theme = 0;
        settings.boot_anim = b[2] ? 1 : 0;
        settings.dev_mode = b[3] ? 1 : 0;
        if(b[5] < CAT_COUNT) settings.last_cat = b[5];
    }
    else if(n != -1) {
        plus_log("Réglages illisibles (%ld) : défauts", n);
    }
    encode(&settings, stored);
}

bool settings_save(void)
{
    uint8_t b[SETTINGS_BYTES];
    encode(&settings, b);
    if(!plus_save_put(LC_SAVE_ID, LC_SAVE_VERSION, b, sizeof b)) return false;
    if(plus_save_commit() != PLUS_SAVE_OK) {
        plus_log("Échec de l'écriture des réglages");
        return false;
    }
    memcpy(stored, b, sizeof b);
    return true;
}

bool settings_save_if_changed(void)
{
    uint8_t b[SETTINGS_BYTES];
    encode(&settings, b);
    if(!memcmp(b, stored, sizeof b)) return true;
    return settings_save();
}

void settings_apply(void)
{
    plus_i18n_set_lang((plus_lang_t)settings.lang);
    if(!theme_available(settings.theme)) settings.theme = 0;
    plus_ui_set_theme(&theme_get(settings.theme)->colors);
}

/* --- Code secret --- */

void code_default(struct lc_code *c)
{
    static plus_key_t const konami[] = {
        PLUS_KEY_UP, PLUS_KEY_UP, PLUS_KEY_DOWN, PLUS_KEY_DOWN,
        PLUS_KEY_LEFT, PLUS_KEY_RIGHT, PLUS_KEY_LEFT, PLUS_KEY_RIGHT,
        PLUS_KEY_OK,
    };
    c->len = (int)(sizeof konami / sizeof *konami);
    memcpy(c->keys, konami, sizeof konami);
}

/* Touches interdites dans un code : elles ont déjà un rôle partout. */
static bool reserved(plus_key_t k)
{
    return k == PLUS_KEY_HOME || k == PLUS_KEY_AC || k == PLUS_KEY_BACK ||
           k == PLUS_KEY_DEL || k == PLUS_KEY_EXE;
}

static bool is_sep(char c)
{
    return c == ' ' || c == '\t' || c == ',' || c == '\r';
}

/* Lit la liste de touches d'une ligne "secret = ...". */
static bool parse_keys(char const *p, char const *end, struct lc_code *out)
{
    struct lc_code c = { .len = 0 };
    char word[16];

    while(p < end) {
        while(p < end && is_sep(*p)) p++;
        if(p >= end || *p == '#') break;
        size_t n = 0;
        while(p < end && !is_sep(*p) && *p != '#') {
            if(n + 1 >= sizeof word) return false;   /* nom trop long */
            word[n++] = *p++;
        }
        word[n] = 0;
        plus_key_t k = plus_key_from_id(word);
        if(k == PLUS_KEY_NONE || reserved(k)) return false;
        if(c.len >= LC_CODE_MAX) return false;
        c.keys[c.len++] = k;
    }
    if(c.len < LC_CODE_MIN) return false;
    *out = c;
    return true;
}

bool config_parse(char const *text, struct lc_code *c)
{
    bool found = false;
    char const *line = text;

    while(line && *line) {
        char const *end = strchr(line, '\n');
        if(!end) end = line + strlen(line);
        char const *p = line;
        while(p < end && is_sep(*p)) p++;

        static char const key[] = "secret";
        size_t klen = sizeof key - 1;
        bool match = (size_t)(end - p) > klen;
        for(size_t i = 0; match && i < klen; i++)
            if(tolower((unsigned char)p[i]) != key[i]) match = false;
        if(match) {
            p += klen;
            while(p < end && is_sep(*p)) p++;
            if(p < end && *p == '=') {
                struct lc_code tmp;
                if(parse_keys(p + 1, end, &tmp)) {
                    *c = tmp;
                    found = true;
                }
                else {
                    plus_log("PLUSOS.CFG : code secret invalide, ignoré");
                }
            }
        }
        line = *end ? end + 1 : NULL;
    }
    return found;
}

void config_load(void)
{
    code_default(&secret_code);

    static char text[1024];
    long n = plus_fs_read(LC_CFG_FILE, text, sizeof text - 1);
    if(n == -1) return;   /* pas de fichier : code par défaut */
    if(n < 0) {
        plus_log("PLUSOS.CFG trop gros (> %d octets), ignoré", (int)sizeof text - 1);
        return;
    }
    text[n] = 0;
    if(config_parse(text, &secret_code))
        plus_log("PLUSOS.CFG : code secret de %d touches", secret_code.len);
}

bool code_matches(struct lc_code const *c, plus_key_t const *history, int n)
{
    if(c->len <= 0 || n < c->len) return false;
    for(int i = 0; i < c->len; i++)
        if(history[n - c->len + i] != c->keys[i]) return false;
    return true;
}
