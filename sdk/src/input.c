// PlusSDK : état du clavier, file d'événements et répétition automatique.
// Code portable : le HAL ne fournit que des appuis et relâchements bruts.
#include <plus/input.h>
#include <plus/sys.h>
#include <plus/time.h>
#include <ctype.h>
#include <string.h>
#include "hal.h"

#define QUEUE_SIZE 32

static bool down[PLUS_KEY_COUNT];
static bool pressed[PLUS_KEY_COUNT];
static bool released[PLUS_KEY_COUNT];
static uint32_t next_repeat[PLUS_KEY_COUNT];

static plus_event_t queue[QUEUE_SIZE];
static int q_head = 0, q_len = 0;

static uint32_t rep_first = 400, rep_next = 100;
static bool rep_all = false;
static bool emergency = false;

static void push(plus_event_type_t type, plus_key_t key, uint32_t t)
{
    if(q_len == QUEUE_SIZE) {
        /* File pleine : on perd le plus ancien événement. */
        q_head = (q_head + 1) % QUEUE_SIZE;
        q_len--;
    }
    plus_event_t *ev = &queue[(q_head + q_len) % QUEUE_SIZE];
    ev->type = type;
    ev->key = key;
    ev->time_ms = t;
    q_len++;
}

static bool repeats(plus_key_t k)
{
    if(rep_first == 0) return false;
    if(rep_all) return true;
    return k == PLUS_KEY_UP || k == PLUS_KEY_DOWN || k == PLUS_KEY_LEFT ||
           k == PLUS_KEY_RIGHT;
}

/* Lit le HAL, met à jour l'état et produit les répétitions dues. */
static void pump(void)
{
    struct hal_key_event raw;
    uint32_t now = plus_time_ms();

    while(hal_poll_key(&raw)) {
        plus_key_t k = raw.key;
        if(k <= PLUS_KEY_NONE || k >= PLUS_KEY_COUNT) continue;
        if(raw.down) {
            if(down[k]) continue;   /* appui déjà connu */
            down[k] = true;
            pressed[k] = true;
            next_repeat[k] = now + rep_first;
            push(PLUS_EV_DOWN, k, now);
        }
        else {
            if(!down[k]) continue;
            down[k] = false;
            released[k] = true;
            push(PLUS_EV_UP, k, now);
        }
    }

    /* Sortie d'urgence : SHIFT + ALPHA + AC (voir <plus/sys.h>). */
    if(!emergency && down[PLUS_KEY_SHIFT] && down[PLUS_KEY_ALPHA] &&
       down[PLUS_KEY_AC]) {
        emergency = true;
        plus_log("Sortie d'urgence");
        hal_emergency_exit();
    }

    for(int k = 1; k < PLUS_KEY_COUNT; k++) {
        if(!down[k] || !repeats((plus_key_t)k)) continue;
        /* Différence signée : juste même quand l'horloge reboucle. */
        if((int32_t)(now - next_repeat[k]) >= 0) {
            push(PLUS_EV_REPEAT, (plus_key_t)k, now);
            next_repeat[k] = now + (rep_next ? rep_next : rep_first);
        }
    }
}

void plus_input_update(void)
{
    memset(pressed, 0, sizeof pressed);
    memset(released, 0, sizeof released);
    pump();
}

static bool valid(plus_key_t k)
{
    return k > PLUS_KEY_NONE && k < PLUS_KEY_COUNT;
}

bool plus_key_down(plus_key_t k)     { return valid(k) && down[k]; }
bool plus_key_pressed(plus_key_t k)  { return valid(k) && pressed[k]; }
bool plus_key_released(plus_key_t k) { return valid(k) && released[k]; }

plus_event_t plus_input_next(void)
{
    pump();
    plus_event_t ev = { PLUS_EV_NONE, PLUS_KEY_NONE, plus_time_ms() };
    if(q_len > 0) {
        ev = queue[q_head];
        q_head = (q_head + 1) % QUEUE_SIZE;
        q_len--;
    }
    return ev;
}

plus_key_t plus_input_wait_key(uint32_t timeout_ms)
{
    uint32_t start = plus_time_ms();
    while(!plus_input_quit_requested()) {
        plus_event_t ev = plus_input_next();
        if(ev.type == PLUS_EV_DOWN || ev.type == PLUS_EV_REPEAT)
            return ev.key;
        if(ev.type != PLUS_EV_NONE) continue;
        if(timeout_ms && plus_time_ms() - start >= timeout_ms) break;
        hal_idle();
    }
    return PLUS_KEY_NONE;
}

void plus_input_clear(void)
{
    /* Lit ce qui attend pour garder un état juste, puis vide la file. Les
       touches encore enfoncées ne produiront pas de nouvel appui. */
    pump();
    q_len = 0;
    q_head = 0;
    memset(pressed, 0, sizeof pressed);
    memset(released, 0, sizeof released);
    uint32_t now = plus_time_ms();
    for(int k = 0; k < PLUS_KEY_COUNT; k++)
        next_repeat[k] = now + rep_first;
}

void plus_input_set_repeat(uint32_t first_ms, uint32_t next_ms, bool all_keys)
{
    rep_first = first_ms;
    rep_next = next_ms;
    rep_all = all_keys;
}

bool plus_input_quit_requested(void)
{
    return emergency || hal_quit_requested();
}

bool plus_emergency_requested(void)
{
    return emergency;
}

bool plus_input_held(plus_key_t k)
{
    return valid(k) && hal_key_held(k);
}

/* Remise à zéro complète (plus_init). */
void input_reset(void)
{
    memset(down, 0, sizeof down);
    memset(pressed, 0, sizeof pressed);
    memset(released, 0, sizeof released);
    q_len = 0;
    q_head = 0;
    rep_first = 400;
    rep_next = 100;
    rep_all = false;
    emergency = false;
}

static char const *const key_names[PLUS_KEY_COUNT] = {
    [PLUS_KEY_NONE] = "-",
    [PLUS_KEY_UP] = "↑", [PLUS_KEY_DOWN] = "↓",
    [PLUS_KEY_LEFT] = "←", [PLUS_KEY_RIGHT] = "→",
    [PLUS_KEY_OK] = "OK", [PLUS_KEY_BACK] = "BACK", [PLUS_KEY_HOME] = "HOME",
    [PLUS_KEY_TAB_PREV] = "TAB<", [PLUS_KEY_TAB_NEXT] = "TAB>",
    [PLUS_KEY_PAGE_UP] = "PAGE↑", [PLUS_KEY_PAGE_DOWN] = "PAGE↓",
    [PLUS_KEY_SETTINGS] = "SETTINGS", [PLUS_KEY_CATALOG] = "CATALOG",
    [PLUS_KEY_TOOLS] = "TOOLS", [PLUS_KEY_VARIABLE] = "VARIABLE",
    [PLUS_KEY_SHIFT] = "SHIFT", [PLUS_KEY_ALPHA] = "ALPHA",
    [PLUS_KEY_DEL] = "DEL", [PLUS_KEY_AC] = "AC", [PLUS_KEY_EXE] = "EXE",
    [PLUS_KEY_XOT] = "X,θ,T", [PLUS_KEY_FRAC] = "FRAC", [PLUS_KEY_SQRT] = "√",
    [PLUS_KEY_POWER] = "^", [PLUS_KEY_SQUARE] = "x²", [PLUS_KEY_EXPFUN] = "e^x",
    [PLUS_KEY_COMMA] = ",", [PLUS_KEY_SIN] = "sin", [PLUS_KEY_COS] = "cos",
    [PLUS_KEY_TAN] = "tan", [PLUS_KEY_LEFTP] = "(", [PLUS_KEY_RIGHTP] = ")",
    [PLUS_KEY_0] = "0", [PLUS_KEY_1] = "1", [PLUS_KEY_2] = "2",
    [PLUS_KEY_3] = "3", [PLUS_KEY_4] = "4", [PLUS_KEY_5] = "5",
    [PLUS_KEY_6] = "6", [PLUS_KEY_7] = "7", [PLUS_KEY_8] = "8",
    [PLUS_KEY_9] = "9", [PLUS_KEY_DOT] = ".", [PLUS_KEY_EXP10] = "×10^x",
    [PLUS_KEY_NEG] = "(-)", [PLUS_KEY_PLUS] = "+", [PLUS_KEY_MINUS] = "-",
    [PLUS_KEY_MUL] = "×", [PLUS_KEY_DIV] = "÷",
};

char const *plus_key_name(plus_key_t k)
{
    if(k == PLUS_KEY_NONE) return "-";
    if(!valid(k) || !key_names[k]) return "?";
    return key_names[k];
}

/* Identifiants ASCII stables, utilisés par PLUSOS.CFG. */
static char const *const key_ids[PLUS_KEY_COUNT] = {
    [PLUS_KEY_NONE] = "NONE",
    [PLUS_KEY_UP] = "UP", [PLUS_KEY_DOWN] = "DOWN",
    [PLUS_KEY_LEFT] = "LEFT", [PLUS_KEY_RIGHT] = "RIGHT",
    [PLUS_KEY_OK] = "OK", [PLUS_KEY_BACK] = "BACK", [PLUS_KEY_HOME] = "HOME",
    [PLUS_KEY_TAB_PREV] = "TAB_PREV", [PLUS_KEY_TAB_NEXT] = "TAB_NEXT",
    [PLUS_KEY_PAGE_UP] = "PAGE_UP", [PLUS_KEY_PAGE_DOWN] = "PAGE_DOWN",
    [PLUS_KEY_SETTINGS] = "SETTINGS", [PLUS_KEY_CATALOG] = "CATALOG",
    [PLUS_KEY_TOOLS] = "TOOLS", [PLUS_KEY_VARIABLE] = "VARIABLE",
    [PLUS_KEY_SHIFT] = "SHIFT", [PLUS_KEY_ALPHA] = "ALPHA",
    [PLUS_KEY_DEL] = "DEL", [PLUS_KEY_AC] = "AC", [PLUS_KEY_EXE] = "EXE",
    [PLUS_KEY_XOT] = "XOT", [PLUS_KEY_FRAC] = "FRAC", [PLUS_KEY_SQRT] = "SQRT",
    [PLUS_KEY_POWER] = "POWER", [PLUS_KEY_SQUARE] = "SQUARE",
    [PLUS_KEY_EXPFUN] = "EXPFUN", [PLUS_KEY_COMMA] = "COMMA",
    [PLUS_KEY_SIN] = "SIN", [PLUS_KEY_COS] = "COS", [PLUS_KEY_TAN] = "TAN",
    [PLUS_KEY_LEFTP] = "LEFTP", [PLUS_KEY_RIGHTP] = "RIGHTP",
    [PLUS_KEY_0] = "0", [PLUS_KEY_1] = "1", [PLUS_KEY_2] = "2",
    [PLUS_KEY_3] = "3", [PLUS_KEY_4] = "4", [PLUS_KEY_5] = "5",
    [PLUS_KEY_6] = "6", [PLUS_KEY_7] = "7", [PLUS_KEY_8] = "8",
    [PLUS_KEY_9] = "9", [PLUS_KEY_DOT] = "DOT", [PLUS_KEY_EXP10] = "EXP10",
    [PLUS_KEY_NEG] = "NEG", [PLUS_KEY_PLUS] = "PLUS", [PLUS_KEY_MINUS] = "MINUS",
    [PLUS_KEY_MUL] = "MUL", [PLUS_KEY_DIV] = "DIV",
};

char const *plus_key_id(plus_key_t k)
{
    int i = (int)k;
    if(i < 0 || i >= PLUS_KEY_COUNT || !key_ids[i]) return "NONE";
    return key_ids[i];
}

plus_key_t plus_key_from_id(char const *id)
{
    if(!id) return PLUS_KEY_NONE;
    for(int k = 1; k < PLUS_KEY_COUNT; k++) {
        char const *a = key_ids[k], *b = id;
        while(*a && *b && toupper((unsigned char)*b) == *a) { a++; b++; }
        if(!*a && !*b) return (plus_key_t)k;
    }
    return PLUS_KEY_NONE;
}
