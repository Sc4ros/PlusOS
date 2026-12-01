// Mémoire (PlusOS) : regarde la suite de couleurs, puis rejoue-la.
// Chaque manche réussie ajoute une couleur. Flèches (ou 8 6 2 4) : les
// quatre touches. Jeu original de mémoire.
#include "memoire.h"
#include <stdio.h>
#include <string.h>

#define CX (PLUS_W / 2)
#define CY 120
#define GAP_MS 160
#define GOOD_MS 700
#define PRESS_MS 220

static struct memoire_state s;

struct memoire_state *memoire_state(void) { return &s; }

/* Durée d'allumage pendant l'affichage : plus rapide quand la suite s'allonge. */
static uint32_t on_ms(void)
{
    int ms = 520 - s.len * 20;
    return (uint32_t)(ms < 240 ? 240 : ms);
}

static void add_step(void)
{
    if(s.len < MEM_MAX) s.seq[s.len++] = (uint8_t)plus_rand_range(4);
    s.phase = MEM_SHOW;
    s.pos = 0;
    s.phase_at = s.now_ms + 400;   /* petite pause avant de montrer */
    s.lit = -1;
}

static void memoire_start(void)
{
    memset(&s, 0, sizeof s);
    s.lit = -1;
    add_step();
}

void memoire_press(int pad)
{
    if(s.over || s.phase != MEM_INPUT || pad < 0 || pad > 3) return;
    s.lit = pad;
    s.lit_until = s.now_ms + PRESS_MS;
    if(s.seq[s.pos] != pad) {
        s.over = true;
        return;
    }
    s.pos++;
    if(s.pos == s.len) {
        s.best_len = s.len;
        s.phase = MEM_GOOD;
        s.phase_at = s.now_ms;
    }
}

static void memoire_key(plus_key_t key, bool repeat)
{
    if(repeat) return;
    switch(key) {
    case PLUS_KEY_UP: case PLUS_KEY_8: memoire_press(0); break;
    case PLUS_KEY_RIGHT: case PLUS_KEY_6: memoire_press(1); break;
    case PLUS_KEY_DOWN: case PLUS_KEY_2: memoire_press(2); break;
    case PLUS_KEY_LEFT: case PLUS_KEY_4: memoire_press(3); break;
    default: break;
    }
}

static bool memoire_step(uint32_t now)
{
    s.now_ms = now;
    int before = s.lit;

    if(s.phase == MEM_SHOW && (int32_t)(now - s.phase_at) >= 0) {
        /* Chaque couleur : allumée on_ms, puis éteinte GAP_MS. */
        uint32_t t = now - s.phase_at, slot = on_ms() + GAP_MS;
        int i = (int)(t / slot);
        if(i >= s.len) {
            s.phase = MEM_INPUT;
            s.pos = 0;
            s.lit = -1;
        }
        else {
            s.lit = (t % slot) < on_ms() ? s.seq[i] : -1;
        }
    }
    else if(s.phase == MEM_INPUT || s.phase == MEM_GOOD) {
        if(s.lit >= 0 && (int32_t)(now - s.lit_until) >= 0) s.lit = -1;
        if(s.phase == MEM_GOOD && now - s.phase_at >= GOOD_MS) add_step();
    }
    return s.lit != before || s.phase == MEM_GOOD;
}

static int32_t memoire_score(void) { return s.best_len; }
static bool memoire_over(void) { return s.over; }

static plus_color_t const pad_on[4] = {
    PLUS_RGB(255, 110, 120), PLUS_RGB(110, 180, 255),
    PLUS_RGB(255, 214, 90), PLUS_RGB(110, 230, 150),
};
static plus_color_t const pad_off[4] = {
    PLUS_RGB(120, 40, 55), PLUS_RGB(35, 70, 130),
    PLUS_RGB(130, 100, 30), PLUS_RGB(35, 110, 70),
};

/* Une touche : rectangle aux coins coupés. */
static void pad(int x, int y, int w, int h, plus_color_t c)
{
    for(int i = 0; i < h; i++) {
        int cut = i < 6 ? 6 - i : (i >= h - 6 ? i - (h - 7) : 0);
        plus_gfx_hline(x + cut, x + w - 1 - cut, y + i, c);
    }
}

static void memoire_draw(void)
{
    plus_gfx_clear(PLUS_RGB(20, 18, 34));
    game_hud(PLUS_TR("Mémoire", "Memory"), s.best_len);

    static int const rect[4][4] = {
        { CX - 45, CY - 92, 90, 56 },     /* haut */
        { CX + 50, CY - 28, 90, 56 },     /* droite */
        { CX - 45, CY + 36, 90, 56 },     /* bas */
        { CX - 140, CY - 28, 90, 56 },    /* gauche */
    };
    static char const *const arrows[4] = { "↑", "→", "↓", "←" };
    for(int i = 0; i < 4; i++) {
        bool on = (s.lit == i);
        if(on) pad(rect[i][0] - 3, rect[i][1] - 3, rect[i][2] + 6, rect[i][3] + 6,
                   PLUS_RGB(255, 255, 255));
        pad(rect[i][0], rect[i][1], rect[i][2], rect[i][3], on ? pad_on[i] : pad_off[i]);
        struct plus_text_style st = { on ? PLUS_WHITE : pad_on[i], PLUS_NONE,
            PLUS_ALIGN_CENTER, 2 };
        plus_text_ex(rect[i][0] + rect[i][2] / 2, rect[i][1] + rect[i][3] / 2 - 8, &st, arrows[i]);
    }

    /* Centre : longueur de la suite et consigne */
    plus_gfx_fill_circle(CX, CY, 24, PLUS_RGB(40, 36, 64));
    plus_gfx_circle(CX, CY, 24, PLUS_RGB(90, 84, 130));
    char num[8];
    snprintf(num, sizeof num, "%d", s.len);
    struct plus_text_style st = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_CENTER, 2 };
    plus_text_ex(CX, CY - 8, &st, num);

    char const *msg = s.phase == MEM_SHOW ? PLUS_TR("Regarde...", "Watch...")
                    : s.phase == MEM_INPUT ? PLUS_TR("À toi : rejoue la suite", "Your turn: repeat it")
                    : PLUS_TR("Bravo !", "Well done!");
    st.scale = 1;
    st.fg = PLUS_RGB(170, 165, 210);
    plus_text_ex(CX + 120, CY + 60, &st, msg);
}

plus_game_t const game_memoire = {
    .save_id = "MEMOIRE",
    .name_fr = "Mémoire", .name_en = "Memory",
    .help_fr = "Regarde la suite de couleurs, puis rejoue-la avec les flèches "
               "(ou 8 6 2 4). Chaque manche réussie ajoute une couleur.",
    .help_en = "Watch the color sequence, then repeat it with the arrows (or "
               "8 6 2 4). Each round adds one more color.",
    .start = memoire_start, .key = memoire_key, .step = memoire_step,
    .draw = memoire_draw, .score = memoire_score, .over = memoire_over,
};
