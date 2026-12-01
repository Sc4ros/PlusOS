// Casse-briques (PlusOS) : renvoie la balle avec la raquette et casse
// toutes les briques. ← → : raquette (maintenir). OK ou ↑ : lancer la balle.
// 3 vies ; chaque niveau ajoute une rangée et accélère la balle.
#include "bricks.h"
#include <string.h>

#define FIELD_L (PLUS_SAFE_X + 2)
#define FIELD_R (PLUS_SAFE_X + PLUS_SAFE_W - 2)
#define FIELD_T (PLUS_UI_BAR_H + 2)
#define FIELD_B (PLUS_SAFE_Y + PLUS_SAFE_H)
#define BRICK_W 38
#define BRICK_H 10
#define BRICKS_X (FIELD_L)
#define BRICKS_Y (FIELD_T + 16)
#define PADDLE_W 52
#define PADDLE_H 6
#define PADDLE_Y (FIELD_B - 16)
#define PADDLE_SPEED 3
#define BALL_R 3

static struct bricks_state s;

struct bricks_state *bricks_state(void) { return &s; }

static int32_t speed(void)
{
    return 30 + (s.level - 1) * 4;   /* 1/16 px par étape de 10 ms */
}

static int32_t iabs(int32_t v) { return v < 0 ? -v : v; }

void bricks_build_level(void)
{
    memset(s.hp, 0, sizeof s.hp);
    s.rows = 3 + s.level;
    if(s.rows > BR_ROWS_MAX) s.rows = BR_ROWS_MAX;
    s.left = 0;
    for(int r = 0; r < s.rows; r++)
        for(int c = 0; c < BR_COLS; c++) {
            /* Dès le niveau 2, la rangée du haut est plus solide. */
            s.hp[r][c] = (uint8_t)(r == 0 && s.level >= 2 ? 2 : 1);
            s.left++;
        }
}

static void attach_ball(void)
{
    s.stuck = true;
    s.bx = s.paddle_x * BR_FX;
    s.by = (PADDLE_Y - BALL_R - 1) * BR_FX;
    s.vx = s.vy = 0;
}

void bricks_launch(void)
{
    if(!s.stuck) return;
    s.stuck = false;
    s.vx = speed() / 2;
    s.vy = -speed();
}

static void bricks_start(void)
{
    memset(&s, 0, sizeof s);
    s.lives = 3;
    s.level = 1;
    s.paddle_x = (FIELD_L + FIELD_R) / 2;
    bricks_build_level();
    attach_ball();
    s.next_tick = BR_TICK_MS;
}

/* Brique sous le point (x, y) en pixels : touchée si elle existe. */
static bool hit_brick(int x, int y)
{
    if(x < BRICKS_X || y < BRICKS_Y) return false;
    int c = (x - BRICKS_X) / BRICK_W, r = (y - BRICKS_Y) / BRICK_H;
    if(c >= BR_COLS || r >= s.rows || !s.hp[r][c]) return false;
    s.hp[r][c]--;
    if(!s.hp[r][c]) {
        s.left--;
        s.score += 10 * (s.rows - r);
    }
    return true;
}

/* Un des quatre bords de la balle touche-t-il une brique ? */
static bool ball_hits(void)
{
    int x = s.bx / BR_FX, y = s.by / BR_FX;
    return hit_brick(x - BALL_R, y) || hit_brick(x + BALL_R, y) ||
           hit_brick(x, y - BALL_R) || hit_brick(x, y + BALL_R);
}

void bricks_tick(int dir)
{
    if(s.over) return;
    s.paddle_x += dir * PADDLE_SPEED;
    int half = PADDLE_W / 2;
    if(s.paddle_x < FIELD_L + half) s.paddle_x = FIELD_L + half;
    if(s.paddle_x > FIELD_R - half) s.paddle_x = FIELD_R - half;
    if(s.stuck) { attach_ball(); return; }

    /* Axe x, puis axe y : on sait de quel côté la balle a touché. */
    s.bx += s.vx;
    int x = s.bx / BR_FX;
    if(x - BALL_R < FIELD_L) { s.bx = (FIELD_L + BALL_R) * BR_FX; s.vx = iabs(s.vx); }
    if(x + BALL_R > FIELD_R) { s.bx = (FIELD_R - BALL_R) * BR_FX; s.vx = -iabs(s.vx); }
    if(ball_hits()) { s.bx -= s.vx; s.vx = -s.vx; }

    int32_t prev_y = s.by;
    s.by += s.vy;
    int y = s.by / BR_FX;
    if(y - BALL_R < FIELD_T) { s.by = (FIELD_T + BALL_R) * BR_FX; s.vy = iabs(s.vy); }
    if(ball_hits()) { s.by = prev_y; s.vy = -s.vy; }

    /* Raquette : l'angle dépend de l'endroit touché. */
    x = s.bx / BR_FX;
    y = s.by / BR_FX;
    if(s.vy > 0 && y + BALL_R >= PADDLE_Y && prev_y / BR_FX + BALL_R < PADDLE_Y + 2 &&
       x >= s.paddle_x - half - BALL_R && x <= s.paddle_x + half + BALL_R) {
        int32_t off = (int32_t)(x - s.paddle_x) * 256 / half;   /* -256..256 */
        if(off < -256) off = -256;
        if(off > 256) off = 256;
        s.vx = speed() * off * 3 / 4 / 256;
        s.vy = -(speed() - iabs(s.vx) / 3);
        s.by = (PADDLE_Y - BALL_R - 1) * BR_FX;
    }

    if(y - BALL_R > FIELD_B) {
        s.lives--;
        if(s.lives <= 0) { s.over = true; return; }
        attach_ball();
    }
    if(s.left == 0) {
        s.level++;
        s.score += 100;
        bricks_build_level();
        attach_ball();
    }
}

static void bricks_key(plus_key_t key, bool repeat)
{
    if(repeat || s.over) return;
    if(key == PLUS_KEY_OK || key == PLUS_KEY_UP || key == PLUS_KEY_EXE) bricks_launch();
}

static bool bricks_step(uint32_t now)
{
    int dir = (plus_key_down(PLUS_KEY_RIGHT) ? 1 : 0) - (plus_key_down(PLUS_KEY_LEFT) ? 1 : 0);
    bool moved = false;
    /* Au plus 10 étapes par appel : pas de rattrapage infini après une pause. */
    for(int i = 0; i < 10 && (int32_t)(now - s.next_tick) >= 0; i++) {
        bricks_tick(dir);
        s.next_tick += BR_TICK_MS;
        moved = true;
    }
    if((int32_t)(now - s.next_tick) >= 0) s.next_tick = now + BR_TICK_MS;
    return moved;
}

static plus_color_t const row_colors[BR_ROWS_MAX] = {
    PLUS_RGB(240, 80, 90), PLUS_RGB(250, 140, 60), PLUS_RGB(250, 200, 60),
    PLUS_RGB(110, 210, 100), PLUS_RGB(60, 190, 200), PLUS_RGB(80, 140, 250),
    PLUS_RGB(170, 110, 240),
};

static void bricks_draw(void)
{
    plus_gfx_clear(PLUS_RGB(14, 18, 34));
    game_hud(PLUS_TR("Casse-briques", "Brick breaker"), s.score);

    /* Fond étoilé discret, fixe */
    for(int i = 0; i < 40; i++) {
        int x = FIELD_L + (i * 97) % (FIELD_R - FIELD_L);
        int y = FIELD_T + (i * 53) % (FIELD_B - FIELD_T);
        plus_gfx_pixel(x, y, PLUS_RGB(50, 60, 90));
    }

    for(int r = 0; r < s.rows; r++) {
        for(int c = 0; c < BR_COLS; c++) {
            if(!s.hp[r][c]) continue;
            int x = BRICKS_X + c * BRICK_W, y = BRICKS_Y + r * BRICK_H;
            plus_color_t col = row_colors[r];
            plus_gfx_fill_rect(x + 1, y + 1, BRICK_W - 2, BRICK_H - 2, col);
            plus_gfx_hline(x + 1, x + BRICK_W - 2, y + 1, PLUS_RGB(255, 255, 255));
            plus_gfx_hline(x + 1, x + BRICK_W - 2, y + BRICK_H - 2, PLUS_RGB(30, 30, 50));
            if(s.hp[r][c] > 1)   /* brique solide : un liseré */
                plus_gfx_rect(x + 4, y + 3, BRICK_W - 8, BRICK_H - 6, PLUS_RGB(255, 255, 255));
        }
    }

    int px = s.paddle_x - PADDLE_W / 2;
    plus_gfx_fill_rect(px, PADDLE_Y, PADDLE_W, PADDLE_H, PLUS_RGB(220, 230, 255));
    plus_gfx_fill_rect(px + 4, PADDLE_Y + 2, PADDLE_W - 8, 2, PLUS_RGB(90, 150, 250));

    plus_gfx_fill_circle(s.bx / BR_FX, s.by / BR_FX, BALL_R, PLUS_WHITE);

    for(int i = 0; i < s.lives; i++)
        plus_gfx_fill_circle(FIELD_L + 6 + i * 10, FIELD_T + 6, 3, PLUS_RGB(240, 80, 90));
    plus_textf(FIELD_R - 60, FIELD_T + 2, PLUS_RGB(150, 165, 200),
        PLUS_TR("Niveau %d", "Level %d"), s.level);

    if(s.stuck) {
        struct plus_text_style st = { PLUS_RGB(200, 210, 240), PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(PLUS_W / 2, PADDLE_Y - 40, &st,
            PLUS_TR("OK : lancer   ← → : raquette", "OK: launch   ← →: paddle"));
    }
}

static int32_t bricks_score(void) { return s.score; }
static bool bricks_over(void) { return s.over; }

plus_game_t const game_bricks = {
    .save_id = "BRICKS",
    .name_fr = "Casse-briques", .name_en = "Brick breaker",
    .help_fr = "Maintiens ← → pour bouger la raquette, OK pour lancer la "
               "balle. Casse toutes les briques ; tu as 3 vies.",
    .help_en = "Hold ← → to move the paddle, OK to launch the ball. Break "
               "every brick; you have 3 lives.",
    .start = bricks_start, .key = bricks_key, .step = bricks_step,
    .draw = bricks_draw, .score = bricks_score, .over = bricks_over,
};
