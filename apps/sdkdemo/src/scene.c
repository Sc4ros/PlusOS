// Démo PlusSDK : une image qui utilise toutes les primitives du SDK.
// Le dessin ne dépend que de l'état : les tests de rendu comparent son CRC
// à une référence, et la même image doit sortir sur PC et sur calculatrice.
#include "scene.h"
#include <string.h>

/* Petit sprite 8 x 8 dessiné pour la démo (0x0001 = transparent). */
#define T 0x0001
#define Y PLUS_RGB(255, 200, 0)
#define K PLUS_BLACK
static plus_color_t const star_pixels[64] = {
    T, T, T, Y, Y, T, T, T,
    T, T, T, Y, Y, T, T, T,
    Y, Y, Y, Y, Y, Y, Y, Y,
    T, Y, Y, K, K, Y, Y, T,
    T, T, Y, Y, Y, Y, T, T,
    T, Y, Y, T, T, Y, Y, T,
    T, Y, T, T, T, T, Y, T,
    Y, T, T, T, T, T, T, Y,
};
#undef T
#undef Y
#undef K
static struct plus_image const star = { 8, 8, 0x0001, star_pixels };

#define COL_BG     PLUS_RGB(245, 247, 250)
#define COL_BAR    PLUS_RGB(40, 90, 200)
#define COL_TEXT   PLUS_RGB(20, 24, 32)
#define COL_MUTED  PLUS_RGB(110, 118, 130)

void scene_init(struct demo_state *st)
{
    memset(st, 0, sizeof *st);
    st->x = PLUS_W / 2;
    st->y = 120;
}

bool scene_key(struct demo_state *st, plus_key_t key)
{
    st->last_key = key;
    switch(key) {
    case PLUS_KEY_UP:    if(st->y > 40) st->y -= 4; break;
    case PLUS_KEY_DOWN:  if(st->y < PLUS_H - 30) st->y += 4; break;
    case PLUS_KEY_LEFT:  if(st->x > 8) st->x -= 4; break;
    case PLUS_KEY_RIGHT: if(st->x < PLUS_W - 8) st->x += 4; break;
    case PLUS_KEY_OK:
        plus_i18n_set_lang(plus_i18n_lang() == PLUS_LANG_FR ? PLUS_LANG_EN : PLUS_LANG_FR);
        break;
    case PLUS_KEY_PLUS:  st->counter++; break;
    case PLUS_KEY_MINUS: st->counter--; break;
    case PLUS_KEY_HOME:
    case PLUS_KEY_BACK:
        return false;
    default:
        break;
    }
    return true;
}

void scene_draw(struct demo_state const *st)
{
    plus_gfx_clear(COL_BG);

    /* Barre de titre */
    plus_gfx_fill_rect(0, 0, PLUS_W, 22, COL_BAR);
    struct plus_text_style title = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_LEFT, 2 };
    plus_text_ex(PLUS_SAFE_X + 4, 3, &title, "PlusSDK");
    struct plus_text_style right = { PLUS_WHITE, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
    plus_text_ex(PLUS_W - PLUS_SAFE_X - 4, 7, &right, plus_platform_name());

    /* Bords de l'écran et zone sûre */
    plus_gfx_rect(0, 0, PLUS_W, PLUS_H, PLUS_RED);
    plus_gfx_rect(PLUS_SAFE_X, PLUS_SAFE_Y, PLUS_SAFE_W, PLUS_SAFE_H, COL_MUTED);

    /* Texte et traductions */
    plus_text(PLUS_SAFE_X + 6, 30, COL_TEXT,
        PLUS_TR("Démo du SDK : même rendu sur PC et calculatrice.",
                "SDK demo: same pixels on PC and calculator."));
    plus_textf(PLUS_SAFE_X + 6, 42, COL_TEXT, "%s : %s   %s : %d",
        plus_tr(PLUS_STR_LANGUAGE), plus_i18n_code(plus_i18n_lang()),
        plus_tr(PLUS_STR_SCORE), st->counter);
    plus_text(PLUS_SAFE_X + 6, 54, COL_MUTED,
        "àâçéèêëîïôùû ÀÇÉÈ « » ° ² × ÷ π √ θ ← ↑ → ↓");

    /* Primitives : rectangles, lignes, cercles */
    static plus_color_t const palette[6] = {
        PLUS_RGB(230, 60, 60), PLUS_RGB(240, 150, 30), PLUS_RGB(240, 220, 40),
        PLUS_RGB(60, 180, 80), PLUS_RGB(50, 120, 220), PLUS_RGB(150, 80, 200),
    };
    for(int i = 0; i < 6; i++)
        plus_gfx_fill_rect(PLUS_SAFE_X + 6 + i * 14, 70, 12, 12, palette[i]);
    for(int i = 0; i < 8; i++)
        plus_gfx_line(PLUS_SAFE_X + 100, 70, PLUS_SAFE_X + 100 + i * 8, 96, COL_BAR);
    plus_gfx_circle(PLUS_SAFE_X + 190, 84, 13, COL_TEXT);
    plus_gfx_fill_circle(PLUS_SAFE_X + 225, 84, 13, palette[(st->frame / 8) % 6]);

    /* Découpage : un texte agrandi coupé par un cadre */
    plus_gfx_rect(PLUS_SAFE_X + 250, 70, 122, 28, COL_MUTED);
    plus_gfx_clip(PLUS_SAFE_X + 251, 71, 120, 26);
    struct plus_text_style big = { COL_BAR, PLUS_NONE, PLUS_ALIGN_LEFT, 3 };
    plus_text_ex(PLUS_SAFE_X + 252 - (st->frame % 60), 72, &big, "CLIP CLIP");
    plus_gfx_clip_reset();

    /* Curseur : sprite avec transparence */
    plus_gfx_image(st->x - 4, st->y - 4, &star);
    plus_gfx_rect(st->x - 6, st->y - 6, 12, 12, COL_TEXT);

    /* Pied de page */
    plus_gfx_hline(0, PLUS_W - 1, PLUS_H - 22, COL_MUTED);
    plus_textf(PLUS_SAFE_X + 6, PLUS_H - 17, COL_TEXT, "%s %s", PLUS_TR("Touche :", "Key:"),
        plus_key_name(st->last_key));
    if(st->frame_ms)
        plus_textf(PLUS_SAFE_X + 150, PLUS_H - 17, COL_MUTED, "%u ms", (unsigned)st->frame_ms);
    struct plus_text_style help = { COL_MUTED, PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
    plus_text_ex(PLUS_W - PLUS_SAFE_X - 6, PLUS_H - 17, &help,
        st->status ? st->status : PLUS_TR("OK langue  +/- compteur  EXE sauver",
                                          "OK lang  +/- counter  EXE save"));
}
