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

/* Si la ligne [p, end) est « key = ... » (sans tenir compte de la casse),
   retourne le début de la valeur, sinon NULL. */
static char const *value_of(char const *p, char const *end, char const *key)
{
    while(p < end && is_sep(*p)) p++;
    size_t klen = strlen(key);
    if((size_t)(end - p) <= klen) return NULL;
    for(size_t i = 0; i < klen; i++)
        if(tolower((unsigned char)p[i]) != key[i]) return NULL;
    p += klen;
    while(p < end && is_sep(*p)) p++;
    return (p < end && *p == '=') ? p + 1 : NULL;
}

bool config_parse(char const *text, struct lc_code *c)
{
    bool found = false;
    char const *line = text;

    while(line && *line) {
        char const *end = strchr(line, '\n');
        if(!end) end = line + strlen(line);
        char const *v = value_of(line, end, "secret");
        if(v) {
            struct lc_code tmp;
            if(parse_keys(v, end, &tmp)) {
                *c = tmp;
                found = true;
            }
            else {
                plus_log("PLUSOS.CFG : code secret invalide, ignoré");
            }
        }
        line = *end ? end + 1 : NULL;
    }
    return found;
}

/* --- Jeux masqués --- */

char hidden_games[LC_HIDE_MAX];

int config_parse_hide(char const *text, char *out, size_t size)
{
    size_t len = 0;
    int count = 0;
    char const *line = text;

    if(size < 2) return 0;
    out[len++] = ' ';
    out[len] = 0;
    while(line && *line) {
        char const *end = strchr(line, '\n');
        if(!end) end = line + strlen(line);
        char const *p = value_of(line, end, "hide");
        while(p && p < end) {
            while(p < end && is_sep(*p)) p++;
            if(p >= end || *p == '#') break;
            char const *w = p;
            while(p < end && !is_sep(*p) && *p != '#') p++;
            size_t n = (size_t)(p - w);
            if(len + n + 2 > size) {
                plus_log("PLUSOS.CFG : liste hide trop longue, coupée");
                return count;
            }
            for(size_t i = 0; i < n; i++)
                out[len++] = (char)toupper((unsigned char)w[i]);
            out[len++] = ' ';
            out[len] = 0;
            count++;
        }
        line = *end ? end + 1 : NULL;
    }
    return count;
}

bool config_hidden(char const *save_id)
{
    if(!save_id || !hidden_games[0]) return false;
    char want[16];
    size_t n = strlen(save_id);
    if(n + 3 > sizeof want) return false;
    want[0] = ' ';
    memcpy(want + 1, save_id, n);
    want[n + 1] = ' ';
    want[n + 2] = 0;
    return strstr(hidden_games, want) != NULL;
}

void config_load(void)
{
    code_default(&secret_code);
    hidden_games[0] = 0;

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
    int hidden = config_parse_hide(text, hidden_games, sizeof hidden_games);
    if(hidden) plus_log("PLUSOS.CFG : %d jeu(x) masqué(s)", hidden);
}

bool code_matches(struct lc_code const *c, plus_key_t const *history, int n)
{
    if(c->len <= 0 || n < c->len) return false;
    for(int i = 0; i < c->len; i++)
        if(history[n - c->len + i] != c->keys[i]) return false;
    return true;
}
