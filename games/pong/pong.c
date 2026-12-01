// Raquettes (PlusOS) : jeu original de tennis de table vu de dessus.
// Renvoie la balle, le premier à 7 points gagne.
// Maintenir ↑ ↓ : raquette. La balle accélère au fil des échanges.
#include "pong.h"
#include <string.h>

#define FIELD_L (PLUS_SAFE_X + 2)
#define FIELD_R (PLUS_SAFE_X + PLUS_SAFE_W - 2)
#define FIELD_T (PLUS_UI_BAR_H + 4)
#define FIELD_B (PLUS_SAFE_Y + PLUS_SAFE_H - 2)
#define PAD_H 34
#define PAD_W 5
#define PLAYER_X (FIELD_L + 10)
#define CPU_X (FIELD_R - 10 - PAD_W)
#define BALL 5
#define PAD_SPEED 3
#define CPU_SPEED 2

static struct pong_state s;

struct pong_state *pong_state(void) { return &s; }

static int32_t iabs32(int32_t v) { return v < 0 ? -v : v; }

static void serve(int dir)
{
    s.bx = (FIELD_L + FIELD_R) / 2 * PONG_FX;
    s.by = (FIELD_T + FIELD_B) / 2 * PONG_FX;
    s.vx = s.vy = 0;
    s.serve_wait = 60;          /* 0,6 s */
    s.serve_dir = dir;
    s.rally = 0;
}

static void pong_start(void)
{
    memset(&s, 0, sizeof s);
    s.player_y = s.cpu_y = (FIELD_T + FIELD_B) / 2;
    serve(1);
    s.next_tick = PONG_TICK_MS;
}

static int clamp_pad(int y)
{
    if(y < FIELD_T + PAD_H / 2) return FIELD_T + PAD_H / 2;
    if(y > FIELD_B - PAD_H / 2) return FIELD_B - PAD_H / 2;
    return y;
}

/* Rebond sur une raquette : l'angle dépend de l'endroit touché. */
static void bounce(int pad_y, int dir)
{
    int32_t speed = 28 + s.rally * 2;
    if(speed > 60) speed = 60;
    int32_t off = (s.by / PONG_FX - pad_y) * 256 / (PAD_H / 2);   /* -256..256 */
    if(off < -256) off = -256;
    if(off > 256) off = 256;
    s.vy = speed * off * 3 / 4 / 256;
    s.vx = dir * (speed - iabs32(s.vy) / 3);
    s.rally++;
}

void pong_tick(int dir)
{
    if(s.over) return;
    s.player_y = clamp_pad(s.player_y + dir * PAD_SPEED);

    /* L'ordinateur suit la balle quand elle vient vers lui, avec une vitesse
       limitée : il rate parfois les balles rapides. */
    int target = s.vx > 0 ? s.by / PONG_FX : (FIELD_T + FIELD_B) / 2;
    if(s.cpu_y < target - 3) s.cpu_y += CPU_SPEED;
    else if(s.cpu_y > target + 3) s.cpu_y -= CPU_SPEED;
    s.cpu_y = clamp_pad(s.cpu_y);

    if(s.serve_wait > 0) {
        if(--s.serve_wait == 0) {
            s.vx = s.serve_dir * 26;
            s.vy = (int32_t)plus_rand_range(25) - 12;
        }
        return;
    }

    s.bx += s.vx;
    s.by += s.vy;
    int x = s.bx / PONG_FX, y = s.by / PONG_FX;
    if(y - BALL / 2 < FIELD_T) { s.by = (FIELD_T + BALL / 2) * PONG_FX; s.vy = iabs32(s.vy); }
    if(y + BALL / 2 > FIELD_B) { s.by = (FIELD_B - BALL / 2) * PONG_FX; s.vy = -iabs32(s.vy); }

    if(s.vx < 0 && x - BALL / 2 <= PLAYER_X + PAD_W && x > PLAYER_X - 4 &&
       y >= s.player_y - PAD_H / 2 - 2 && y <= s.player_y + PAD_H / 2 + 2) {
        s.bx = (PLAYER_X + PAD_W + BALL / 2 + 1) * PONG_FX;
        bounce(s.player_y, 1);
    }
    if(s.vx > 0 && x + BALL / 2 >= CPU_X && x < CPU_X + PAD_W + 4 &&
       y >= s.cpu_y - PAD_H / 2 - 2 && y <= s.cpu_y + PAD_H / 2 + 2) {
        s.bx = (CPU_X - BALL / 2 - 1) * PONG_FX;
        bounce(s.cpu_y, -1);
    }

    if(x < FIELD_L) {
        s.cpu++;
        if(s.cpu >= PONG_WIN) s.over = true;
        else serve(-1);
    }
    else if(x > FIELD_R) {
        s.player++;
        if(s.player >= PONG_WIN) s.over = true;
        else serve(1);
    }
}

static void pong_key(plus_key_t key, bool repeat)
{
    (void)key;
    (void)repeat;   /* la raquette se lit par l'état des touches (step) */
}

static bool pong_step(uint32_t now)
{
    int dir = (plus_key_down(PLUS_KEY_DOWN) ? 1 : 0) - (plus_key_down(PLUS_KEY_UP) ? 1 : 0);
    bool moved = false;
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        pong_tick(dir);
        s.next_tick += PONG_TICK_MS;
        moved = true;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + PONG_TICK_MS;
    return moved;
}

static void pong_draw(void)
{
    plus_color_t bg = PLUS_RGB(10, 30, 40), line = PLUS_RGB(40, 90, 100);
    plus_color_t fg = PLUS_RGB(220, 250, 240), accent = PLUS_RGB(90, 230, 200);
    plus_gfx_clear(bg);
    game_hud(PLUS_TR("Raquettes", "Paddles"), s.player);

    plus_gfx_rect(FIELD_L - 1, FIELD_T - 1, FIELD_R - FIELD_L + 2, FIELD_B - FIELD_T + 2, line);
    for(int y = FIELD_T + 2; y < FIELD_B; y += 10)
        plus_gfx_fill_rect((FIELD_L + FIELD_R) / 2 - 1, y, 2, 5, line);

    /* Scores en gros chiffres */
    struct plus_text_style st = { line, PLUS_NONE, PLUS_ALIGN_CENTER, 3 };
    char num[4];
    num[0] = (char)('0' + s.player); num[1] = 0;
    plus_text_ex((FIELD_L + FIELD_R) / 2 - 40, FIELD_T + 8, &st, num);
    num[0] = (char)('0' + s.cpu);
    plus_text_ex((FIELD_L + FIELD_R) / 2 + 40, FIELD_T + 8, &st, num);

    plus_gfx_fill_rect(PLAYER_X, s.player_y - PAD_H / 2, PAD_W, PAD_H, accent);
    plus_gfx_fill_rect(CPU_X, s.cpu_y - PAD_H / 2, PAD_W, PAD_H, fg);
    if(s.serve_wait == 0 || (s.serve_wait / 10) % 2 == 0)
        plus_gfx_fill_rect(s.bx / PONG_FX - BALL / 2, s.by / PONG_FX - BALL / 2, BALL, BALL, fg);

    struct plus_text_style hint = { line, PLUS_NONE, PLUS_ALIGN_LEFT, 1 };
    plus_text_ex(FIELD_L + 4, FIELD_B - 12, &hint, PLUS_TR("↑ ↓ : raquette", "↑ ↓: paddle"));
    hint.align = PLUS_ALIGN_RIGHT;
    plus_text_ex(FIELD_R - 4, FIELD_B - 12, &hint, PLUS_TR("7 points pour gagner", "7 points to win"));
}

static int32_t pong_score(void)
{
    /* Points marqués, plus un bonus de victoire selon l'écart. */
    return s.player * 10 + (s.player >= PONG_WIN ? 50 + (PONG_WIN - s.cpu) * 10 : 0);
}

static bool pong_over(void) { return s.over; }
static bool pong_won(void) { return s.player >= PONG_WIN; }

plus_game_t const game_pong = {
    .save_id = "PONG",
    .name_fr = "Raquettes", .name_en = "Paddles",
    .help_fr = "Maintiens ↑ ↓ pour bouger ta raquette (à gauche). Le premier "
               "à 7 points gagne. La balle accélère à chaque échange.",
    .help_en = "Hold ↑ ↓ to move your paddle (left). First to 7 points wins. "
               "The ball speeds up with every hit.",
    .start = pong_start, .key = pong_key, .step = pong_step,
    .draw = pong_draw, .score = pong_score, .over = pong_over, .won = pong_won,
};
