// Lanceur PlusOS : écrans communs aux petits jeux (titre, partie, pause,
// fin de partie) et record sauvegardé.
#include "lc.h"
#include "game.h"
#include <stdio.h>
#include <string.h>

enum { GS_TITLE, GS_PLAY, GS_PAUSE, GS_OVER };
enum { PAUSE_RESUME, PAUSE_RESTART, PAUSE_QUIT, PAUSE_COUNT };

static plus_game_t const *game;
static int state;
static int32_t best;
static bool new_best;
static plus_ui_list_t pause_list;

/* Horloge de la partie : part de 0 et s'arrête pendant la pause. */
static uint32_t play_start, pause_start, paused_total;
static uint32_t seed_counter;

#define BEST_VERSION 1

static int32_t load_best(void)
{
    return lc_game_best(game);
}

int32_t lc_game_best(plus_game_t const *g)
{
    uint8_t b[4];
    uint16_t version = 0;
    if(!g || plus_save_get(g->save_id, b, sizeof b, &version) != 4 ||
       version != BEST_VERSION)
        return 0;
    /* Petit-boutiste, octet par octet : même fichier partout. */
    return (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 |
                     (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24);
}

static void store_best(int32_t value)
{
    uint32_t v = (uint32_t)value;
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16),
                     (uint8_t)(v >> 24) };
    if(!plus_save_put(game->save_id, BEST_VERSION, b, sizeof b) ||
       plus_save_commit() != PLUS_SAVE_OK)
        plus_log("Record de %s non sauvegardé", game->save_id);
}

/* Retient le score s'il bat le record (une seule écriture par partie). */
static void check_best(void)
{
    int32_t s = game->score();
    if(s > best) {
        best = s;
        new_best = true;
        store_best(s);
    }
}

static uint32_t game_clock(void)
{
    return plus_time_ms() - play_start - paused_total;
}

static void start_game(void)
{
    /* Graine : horloge et nombre de parties, pour varier à chaque fois. */
    plus_rand_seed(plus_time_ms() * 2654435761u + ++seed_counter);
    if(game->repeat_first_ms)
        plus_input_set_repeat(game->repeat_first_ms, game->repeat_next_ms, false);
    game->start();
    play_start = plus_time_ms();
    paused_total = 0;
    new_best = false;
    state = GS_PLAY;
}

void lc_open_game(plus_game_t const *g)
{
    game = g;
    nav_push(&screen_game);
}

static void shell_enter(void)
{
    state = GS_TITLE;
    best = load_best();
    new_best = false;
}

static void shell_leave(void)
{
    if(state == GS_PLAY || state == GS_PAUSE) check_best();
    plus_input_set_repeat(400, 100, false);
}

static void pause_item(int i, char const **label, char const **value, void *ctx)
{
    (void)value;
    (void)ctx;
    switch(i) {
    case PAUSE_RESUME: *label = plus_tr(PLUS_STR_RESUME); break;
    case PAUSE_RESTART: *label = PLUS_TR("Recommencer", "Restart"); break;
    default: *label = plus_tr(PLUS_STR_QUIT); break;
    }
}

static void resume(void)
{
    paused_total += plus_time_ms() - pause_start;
    state = GS_PLAY;
}

static void shell_key(plus_event_t const *ev)
{
    bool down = (ev->type == PLUS_EV_DOWN);
    switch(state) {
    case GS_TITLE:
        if(!down) return;
        if(ev->key == PLUS_KEY_OK || ev->key == PLUS_KEY_EXE) start_game();
        else if(ev->key == PLUS_KEY_BACK) nav_pop();
        break;

    case GS_PLAY:
        if(ev->key == PLUS_KEY_BACK) {
            if(!down) return;
            pause_start = plus_time_ms();
            plus_ui_list_init(&pause_list, PAUSE_COUNT, PAUSE_COUNT);
            state = GS_PAUSE;
            return;
        }
        game->key(ev->key, !down);
        if(game->over()) {
            check_best();
            state = GS_OVER;
        }
        break;

    case GS_PAUSE: {
        plus_ui_action_t a = plus_ui_list_key(&pause_list, ev->key);
        if(a == PLUS_UI_BACK) { if(down) resume(); return; }
        if(a != PLUS_UI_CHOSEN || !down) return;
        if(pause_list.sel == PAUSE_RESUME) resume();
        else if(pause_list.sel == PAUSE_RESTART) { check_best(); start_game(); }
        else { check_best(); state = GS_TITLE; }
        break;
    }

    case GS_OVER:
        if(!down) return;
        if(ev->key == PLUS_KEY_OK || ev->key == PLUS_KEY_EXE) start_game();
        else if(ev->key == PLUS_KEY_BACK) state = GS_TITLE;
        break;
    }
}

static bool shell_tick(uint32_t now)
{
    (void)now;
    if(state != GS_PLAY) return false;
    bool redraw = game->step(game_clock());
    if(game->over()) {
        check_best();
        state = GS_OVER;
        return true;
    }
    return redraw;
}

static void draw_title(void)
{
    plus_theme_t const *t = plus_ui_theme();
    char const *name = PLUS_TR(game->name_fr, game->name_en);
    plus_gfx_gradient_v(0, PLUS_UI_BAR_H, PLUS_W, PLUS_H - PLUS_UI_BAR_H,
        t->bg, plus_color_mix(t->bg, t->accent, 60));
    lc_bar(name);

    /* Carte centrale avec ombre */
    int cx = PLUS_SAFE_X + 22, cy = PLUS_UI_BAR_H + 10, cw = PLUS_SAFE_W - 44, ch = 168;
    plus_gfx_fill_round_rect(cx + 2, cy + 3, cw, ch, 10, plus_color_mix(t->bg, PLUS_BLACK, 70));
    plus_gfx_fill_round_rect(cx, cy, cw, ch, 10, t->panel);

    /* Grande icône dans un disque */
    lc_app_t const *app = catalog_find_game(game);
    plus_gfx_fill_circle(cx + 52, cy + 46, 36, t->panel_sel);
    plus_gfx_circle(cx + 52, cy + 46, 36, plus_color_mix(t->panel_sel, t->accent, 120));
    if(app) icon_draw_scaled(app->icon, cx + 52, cy + 46, 2);

    struct plus_text_style st = { t->fg, PLUS_NONE, PLUS_ALIGN_LEFT, 3 };
    if(plus_utf8_length(name) > 9) st.scale = 2;
    plus_text_ex(cx + 104, cy + 18, &st, name);

    /* Badge du record */
    char buf[48];
    snprintf(buf, sizeof buf, "%s : %ld", plus_tr(PLUS_STR_BEST), (long)best);
    int bw = plus_text_width(buf) + 16;
    plus_gfx_fill_round_rect(cx + 104, cy + 54, bw, 17, 8, plus_color_mix(t->panel, t->accent, 50));
    st.scale = 1;
    st.fg = t->accent;
    plus_text_ex(cx + 112, cy + 58, &st, buf);

    plus_ui_text_wrap(cx + 16, cy + 96, cw - 32, t->muted, PLUS_TR(game->help_fr, game->help_en));

    /* Bouton Jouer */
    int bx = PLUS_W / 2 - 64, by = cy + ch - 30;
    plus_gfx_fill_round_rect(bx, by + 2, 128, 22, 11, plus_color_mix(t->accent, PLUS_BLACK, 80));
    plus_gfx_fill_round_rect(bx, by, 128, 22, 11, t->accent);
    struct plus_text_style bt = { t->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
    plus_text_ex(PLUS_W / 2, by + 7, &bt, PLUS_TR("OK  Jouer", "OK  Play"));
    plus_ui_hint(PLUS_TR("OK jouer  BACK retour  (BACK en jeu : pause)",
                         "OK play  BACK back  (BACK in game: pause)"));
}

static void shell_draw(void)
{
    switch(state) {
    case GS_TITLE:
        draw_title();
        break;
    case GS_PLAY:
        game->draw();
        break;
    case GS_PAUSE: {
        game->draw();
        plus_ui_dim();
        plus_theme_t const *t = plus_ui_theme();
        int w = 180, h = 24 + PAUSE_COUNT * PLUS_UI_ROW_H + 8;
        int x = (PLUS_W - w) / 2, y = (PLUS_H - h) / 2;
        plus_gfx_fill_round_rect(x + 2, y + 3, w, h, 7, plus_color_mix(t->bg, PLUS_BLACK, 90));
        plus_gfx_fill_round_rect(x, y, w, h, 7, t->accent);
        plus_gfx_fill_round_rect(x + 1, y + 16, w - 2, h - 17, 6, t->panel);
        plus_gfx_fill_rect(x + 1, y + 16, w - 2, 6, t->panel);
        struct plus_text_style st = { t->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(x + w / 2, y + 4, &st, plus_tr(PLUS_STR_PAUSE));
        plus_ui_list_draw(&pause_list, x + 4, y + 22, w - 8, pause_item, NULL);
        break;
    }
    case GS_OVER: {
        game->draw();
        char text[120];
        snprintf(text, sizeof text, "%s : %ld\n%s : %ld%s",
            plus_tr(PLUS_STR_SCORE), (long)game->score(),
            plus_tr(PLUS_STR_BEST), (long)best,
            new_best ? PLUS_TR("\nNouveau record !", "\nNew record!") : "");
        bool won = game->won && game->won();
        plus_ui_dialog(won ? PLUS_TR("Gagné !", "You won!") : plus_tr(PLUS_STR_GAME_OVER), text,
            PLUS_TR("OK rejouer   BACK menu", "OK again   BACK menu"));
        break;
    }
    }
}

lc_screen_t const screen_game = {
    .enter = shell_enter, .leave = shell_leave, .key = shell_key,
    .draw = shell_draw, .tick = shell_tick,
};

void game_hud(char const *name, int32_t score)
{
    char right[32];
    snprintf(right, sizeof right, "%s %ld", plus_tr(PLUS_STR_SCORE), (long)score);
    plus_ui_bar(name, right);
}
