// Solitaire (PlusOS) : la réussite classique en 7 colonnes.
// ← → ↑ ↓ : choisir une pile (↑ ↓ dans une colonne : prendre plus ou moins
// de cartes). OK : prendre puis poser, ou piocher. EXE : envoyer sur les
// fondations. BACK : reposer la main.
#include "solitaire.h"
#include <stdio.h>
#include <string.h>

#define CW 50
#define CH 34
#define COL_X(i) (PLUS_SAFE_X + 2 + (i) * 54)
#define TOP_Y (PLUS_UI_BAR_H + 4)
#define TAB_Y (TOP_Y + CH + 8)

static struct solitaire_state s;

struct solitaire_state *solitaire_state(void) { return &s; }

static int rank(int c) { return c % 13; }
static int suit(int c) { return c / 13; }
static bool red(int c) { return suit(c) == 1 || suit(c) == 2; }

void solitaire_deal(void)
{
    int8_t deck[52];
    for(int i = 0; i < 52; i++) deck[i] = (int8_t)i;
    for(int i = 51; i > 0; i--) {
        int j = (int)plus_rand_range((uint32_t)i + 1);
        int8_t t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }
    int k = 0;
    for(int c = 0; c < SO_COLS; c++) {
        s.ntab[c] = c + 1;
        s.down[c] = c;
        for(int i = 0; i <= c; i++) s.tab[c][i] = deck[k++];
    }
    s.nstock = 0;
    while(k < 52) s.stock[s.nstock++] = deck[k++];
    s.nwaste = 0;
    for(int f = 0; f < 4; f++) s.found[f] = -1;
}

bool solitaire_fits_tab(int c, int t)
{
    if(s.ntab[t] == 0) return rank(c) == 12;          /* colonne vide : un roi */
    int top = s.tab[t][s.ntab[t] - 1];
    return rank(top) == rank(c) + 1 && red(top) != red(c);
}

bool solitaire_fits_found(int c, int f)
{
    return suit(c) == f && s.found[f] == rank(c) - 1;
}

void solitaire_draw(void)
{
    if(s.nstock > 0) {
        s.waste[s.nwaste++] = s.stock[--s.nstock];
    }
    else {
        /* Pioche vide : la défausse redevient la pioche, dans l'ordre. */
        while(s.nwaste > 0) s.stock[s.nstock++] = s.waste[--s.nwaste];
    }
}

static void flip(int t)
{
    if(s.ntab[t] > 0 && s.down[t] == s.ntab[t]) {
        s.down[t]--;
        s.score += 5;
    }
}

/* Cartes du dessus d'une pile, pour un déplacement. */
static int top_card(int pile, int n)
{
    if(pile == SO_WASTE) return n == 1 && s.nwaste ? s.waste[s.nwaste - 1] : -1;
    if(pile >= SO_T0) {
        int t = pile - SO_T0;
        if(n < 1 || n > s.ntab[t] - s.down[t]) return -1;   /* cartes visibles seulement */
        return s.tab[t][s.ntab[t] - n];
    }
    if(pile >= SO_F0 && pile <= SO_F3 && n == 1 && s.found[pile - SO_F0] >= 0)
        return (pile - SO_F0) * 13 + s.found[pile - SO_F0];
    return -1;
}

static void check_win(void)
{
    for(int f = 0; f < 4; f++) if(s.found[f] != 12) return;
    s.score += 200;
    s.over = true;
}

bool solitaire_move(int from, int n, int to)
{
    int c = top_card(from, n);
    if(c < 0 || from == to) return false;
    if(to >= SO_F0 && to <= SO_F3) {
        if(n != 1 || !solitaire_fits_found(c, to - SO_F0)) return false;
    }
    else if(to >= SO_T0) {
        if(!solitaire_fits_tab(c, to - SO_T0)) return false;
    }
    else {
        return false;
    }

    /* Retire les cartes de la pile d'origine */
    int8_t moving[SO_MAXCOL];
    if(from == SO_WASTE) { moving[0] = s.waste[--s.nwaste]; }
    else if(from >= SO_T0) {
        int t = from - SO_T0;
        for(int i = 0; i < n; i++) moving[i] = s.tab[t][s.ntab[t] - n + i];
        s.ntab[t] -= n;
    }
    else {
        moving[0] = (int8_t)c;
        s.found[from - SO_F0]--;
        s.score -= 15;                                 /* reprendre une fondation coûte */
    }
    /* Pose */
    if(to >= SO_F0 && to <= SO_F3) {
        s.found[to - SO_F0] = (int8_t)rank(moving[0]);
        s.score += 10;
    }
    else {
        int t = to - SO_T0;
        for(int i = 0; i < n && s.ntab[t] < SO_MAXCOL; i++) s.tab[t][s.ntab[t]++] = moving[i];
        if(from == SO_WASTE) s.score += 5;
    }
    if(from >= SO_T0) flip(from - SO_T0);
    check_win();
    return true;
}

bool solitaire_auto(int from)
{
    int c = top_card(from, 1);
    if(c < 0) return false;
    return solitaire_move(from, 1, SO_F0 + suit(c));
}

static void solitaire_start(void)
{
    memset(&s, 0, sizeof s);
    solitaire_deal();
    s.cursor = SO_T0;
    s.depth = 1;
    s.held = -1;
}

static bool top_row(int p) { return p < SO_T0; }

static void solitaire_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    int p = s.cursor;
    switch(key) {
    case PLUS_KEY_LEFT:
        if(p == SO_F0) s.cursor = SO_WASTE;
        else if(p != SO_STOCK && p != SO_T0) s.cursor = p - 1;
        s.depth = 1;
        break;
    case PLUS_KEY_RIGHT:
        if(p == SO_WASTE) s.cursor = SO_F0;
        else if(p != SO_F3 && p != SO_T0 + 6) s.cursor = p + 1;
        s.depth = 1;
        break;
    case PLUS_KEY_UP:
        if(!top_row(p) && s.held < 0 && s.depth < s.ntab[p - SO_T0] - s.down[p - SO_T0]) {
            s.depth++;                                   /* prendre une carte de plus */
        }
        else if(!top_row(p)) {
            /* Colonne -> pile du haut au-dessus (pioche, défausse, fondations) */
            int col = p - SO_T0;
            s.cursor = col == 0 ? SO_STOCK : col == 1 ? SO_WASTE : col == 2 ? SO_WASTE : SO_F0 + (col - 3);
            s.depth = 1;
        }
        break;
    case PLUS_KEY_DOWN:
        if(!top_row(p) && s.depth > 1) s.depth--;
        else if(top_row(p)) {
            int col = p == SO_STOCK ? 0 : p == SO_WASTE ? 1 : 3 + (p - SO_F0);
            s.cursor = SO_T0 + col;
            s.depth = 1;
        }
        break;
    case PLUS_KEY_OK:
        if(repeat) break;
        if(s.held >= 0) {
            /* Pose la main ici (ou l'annule si c'est interdit). */
            solitaire_move(s.held, s.held_n, p);
            s.held = -1;
            s.depth = 1;
        }
        else if(p == SO_STOCK) {
            solitaire_draw();
        }
        else if(top_card(p, p >= SO_T0 ? s.depth : 1) >= 0) {
            s.held = p;
            s.held_n = p >= SO_T0 ? s.depth : 1;
        }
        break;
    case PLUS_KEY_EXE:
        if(!repeat && s.held < 0) solitaire_auto(p);
        break;
    case PLUS_KEY_BACK:
        s.held = -1;
        break;
    default:
        break;
    }
}

static bool solitaire_step(uint32_t now)
{
    (void)now;
    return false;
}

/* ===== Dessin des cartes ===== */

static char const *const rank_names[13] = {
    "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "V", "D", "R" };
static char const *const suit_glyph[4] = { "♠", "♥", "♦", "♣" };

static void card_face(int x, int y, int c, bool selected)
{
    plus_color_t ink = red(c) ? PLUS_RGB(210, 40, 50) : PLUS_RGB(30, 30, 40);
    plus_gfx_fill_round_rect(x, y, CW, CH, 4, PLUS_WHITE);
    plus_gfx_round_rect(x, y, CW, CH, 4, selected ? PLUS_RGB(255, 190, 40) : PLUS_RGB(150, 156, 170));
    if(selected) plus_gfx_round_rect(x + 1, y + 1, CW - 2, CH - 2, 3, PLUS_RGB(255, 190, 40));
    char label[8];
    snprintf(label, sizeof label, "%s%s", rank_names[rank(c)], suit_glyph[suit(c)]);
    plus_text(x + 4, y + 3, ink, label);
    struct plus_text_style st = { ink, PLUS_NONE, PLUS_ALIGN_RIGHT, 2 };
    plus_text_ex(x + CW - 4, y + CH - 20, &st, suit_glyph[suit(c)]);
}

static void card_back(int x, int y)
{
    plus_gfx_fill_round_rect(x, y, CW, CH, 4, PLUS_RGB(40, 90, 190));
    plus_gfx_round_rect(x + 3, y + 3, CW - 6, CH - 6, 3, PLUS_RGB(120, 170, 240));
    for(int i = 6; i < CW - 6; i += 6)
        plus_gfx_line(x + i, y + 6, x + i - 3, y + CH - 7, PLUS_RGB(70, 120, 220));
}

static void slot(int x, int y, bool selected, char const *label)
{
    plus_gfx_round_rect(x, y, CW, CH, 4, selected ? PLUS_RGB(255, 190, 40) : PLUS_RGB(30, 110, 70));
    if(label) {
        struct plus_text_style st = { PLUS_RGB(30, 110, 70), PLUS_NONE, PLUS_ALIGN_CENTER, 2 };
        plus_text_ex(x + CW / 2, y + 9, &st, label);
    }
}

static void solitaire_draw_screen(void)
{
    plus_gfx_clear(PLUS_RGB(20, 120, 76));
    game_hud("Solitaire", s.score);

    /* Ligne du haut : pioche, défausse, fondations */
    bool sel;
    sel = s.cursor == SO_STOCK;
    if(s.nstock) card_back(COL_X(0), TOP_Y);
    else slot(COL_X(0), TOP_Y, false, NULL);   /* pioche vide : OK la reforme */
    if(sel) plus_gfx_round_rect(COL_X(0) - 1, TOP_Y - 1, CW + 2, CH + 2, 5, PLUS_RGB(255, 190, 40));
    sel = s.cursor == SO_WASTE;
    if(s.nwaste) card_face(COL_X(1), TOP_Y, s.waste[s.nwaste - 1], sel || s.held == SO_WASTE);
    else slot(COL_X(1), TOP_Y, sel, NULL);
    for(int f = 0; f < 4; f++) {
        sel = s.cursor == SO_F0 + f;
        if(s.found[f] >= 0) card_face(COL_X(3 + f), TOP_Y, f * 13 + s.found[f], sel);
        else slot(COL_X(3 + f), TOP_Y, sel, suit_glyph[f]);
    }

    /* Colonnes : écart réduit si une colonne est longue */
    int avail = PLUS_SAFE_Y + PLUS_SAFE_H - TAB_Y - CH;
    for(int t = 0; t < SO_COLS; t++) {
        int x = COL_X(t), up = s.ntab[t] - s.down[t];
        int dstep = 5, ustep = 12;
        if(s.down[t] * dstep + (up - 1) * ustep > avail && up > 1)
            ustep = (avail - s.down[t] * dstep) / (up - 1);
        if(ustep < 6) ustep = 6;
        sel = s.cursor == SO_T0 + t;
        if(s.ntab[t] == 0) slot(x, TAB_Y, sel, "R");
        int y = TAB_Y;
        for(int i = 0; i < s.ntab[t]; i++) {
            bool face_up = i >= s.down[t];
            /* Cartes prises (ou qui seraient prises) : encadrées */
            int depth = s.held == SO_T0 + t ? s.held_n : (sel ? s.depth : 0);
            bool picked = face_up && i >= s.ntab[t] - depth;
            if(face_up) card_face(x, y, s.tab[t][i], picked);
            else card_back(x, y);
            y += face_up ? ustep : dstep;
        }
    }
    if(s.held >= 0) {
        struct plus_text_style st = { PLUS_RGB(255, 230, 150), PLUS_NONE, PLUS_ALIGN_RIGHT, 1 };
        plus_text_ex(PLUS_SAFE_X + PLUS_SAFE_W - 4, PLUS_SAFE_Y + PLUS_SAFE_H - 11, &st,
            PLUS_TR("OK poser  BACK annuler", "OK drop  BACK cancel"));
    }
}

static int32_t solitaire_score(void) { return s.score; }
static bool solitaire_over(void) { return s.over; }
static bool solitaire_won(void) { return s.over; }

plus_game_t const game_solitaire = {
    .save_id = "SOLITAIR",
    .name_fr = "Solitaire", .name_en = "Solitaire",
    .help_fr = "Range les cartes sur les 4 fondations, de l'as au roi. Dans "
               "les colonnes, on alterne rouge et noir en descendant. OK prend "
               "et pose, ↑ ↓ choisit combien de cartes, EXE range une carte.",
    .help_en = "Build the 4 foundations from ace to king. In the columns, "
               "alternate red and black going down. OK picks and drops, ↑ ↓ "
               "chooses how many cards, EXE sends a card to a foundation.",
    .start = solitaire_start, .key = solitaire_key, .step = solitaire_step,
    .draw = solitaire_draw_screen, .score = solitaire_score, .over = solitaire_over,
    .won = solitaire_won,
};
