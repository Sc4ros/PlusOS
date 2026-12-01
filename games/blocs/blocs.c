// Blocs (PlusOS) : des pièces de 4 cases tombent ; une ligne remplie
// disparaît. Jeu original dans le genre « blocs qui tombent ».
//
// ← → : déplacer. ↓ : descendre plus vite. ↑ ou OK : tourner.
// ALPHA : tourner dans l'autre sens. EXE : faire tomber d'un coup.
#include "blocs.h"
#include <string.h>

#define CELL 9
#define OX (PLUS_W / 2 - BLOCS_W * CELL / 2)
#define OY (PLUS_UI_BAR_H + 8)

static struct blocs_state s;

struct blocs_state *blocs_state(void) { return &s; }

/* Formes : cases dans une boîte de n x n (rotation autour de son centre). */
static struct { int n; int8_t c[4][2]; } const shapes[BLOCS_TYPES] = {
    { 4, { {0, 1}, {1, 1}, {2, 1}, {3, 1} } },   /* barre */
    { 2, { {0, 0}, {1, 0}, {0, 1}, {1, 1} } },   /* carré */
    { 3, { {1, 0}, {0, 1}, {1, 1}, {2, 1} } },   /* T */
    { 3, { {1, 0}, {2, 0}, {0, 1}, {1, 1} } },   /* S */
    { 3, { {0, 0}, {1, 0}, {1, 1}, {2, 1} } },   /* Z */
    { 3, { {0, 0}, {0, 1}, {1, 1}, {2, 1} } },   /* J */
    { 3, { {2, 0}, {0, 1}, {1, 1}, {2, 1} } },   /* L */
};

/* Palette propre à PlusOS (une couleur par forme). */
static plus_color_t const colors[BLOCS_TYPES] = {
    PLUS_RGB(250, 110, 100), PLUS_RGB(250, 190, 60), PLUS_RGB(170, 110, 240),
    PLUS_RGB(150, 220, 80), PLUS_RGB(240, 110, 190), PLUS_RGB(90, 150, 250),
    PLUS_RGB(60, 200, 190),
};

void blocs_cells(struct blocs_piece const *p, int out[4][2])
{
    int n = shapes[p->type].n;
    for(int i = 0; i < 4; i++) {
        int x = shapes[p->type].c[i][0], y = shapes[p->type].c[i][1];
        for(int r = 0; r < (p->rot & 3); r++) {
            int t = x;
            x = n - 1 - y;
            y = t;
        }
        out[i][0] = p->x + x;
        out[i][1] = p->y + y;
    }
}

bool blocs_fits(struct blocs_piece const *p)
{
    int c[4][2];
    blocs_cells(p, c);
    for(int i = 0; i < 4; i++) {
        int x = c[i][0], y = c[i][1];
        if(x < 0 || x >= BLOCS_W || y < 0 || y >= BLOCS_H) return false;
        if(s.board[y][x]) return false;
    }
    return true;
}

/* Sac de 7 : chaque forme sort une fois avant qu'on remélange. */
static int bag_next(void)
{
    if(s.bag_pos >= BLOCS_TYPES) {
        for(int i = 0; i < BLOCS_TYPES; i++) s.bag[i] = (uint8_t)i;
        for(int i = BLOCS_TYPES - 1; i > 0; i--) {
            int j = (int)plus_rand_range((uint32_t)i + 1);
            uint8_t t = s.bag[i];
            s.bag[i] = s.bag[j];
            s.bag[j] = t;
        }
        s.bag_pos = 0;
    }
    return s.bag[s.bag_pos++];
}

static void spawn(void)
{
    s.cur.type = s.next;
    s.next = bag_next();
    s.cur.rot = 0;
    s.cur.x = shapes[s.cur.type].n == 2 ? 4 : 3;
    s.cur.y = BLOCS_HIDDEN - 1;   /* visible dès son apparition */
    if(!blocs_fits(&s.cur)) s.over = true;
}

uint32_t blocs_fall_interval(void)
{
    int ms = 800 - (s.level - 1) * 70;
    return (uint32_t)(ms < 60 ? 60 : ms);
}

int blocs_clear_lines(void)
{
    int cleared = 0;
    for(int y = BLOCS_H - 1; y >= 0; y--) {
        bool full = true;
        for(int x = 0; x < BLOCS_W; x++) if(!s.board[y][x]) { full = false; break; }
        if(!full) continue;
        memmove(&s.board[1], &s.board[0], (size_t)y * sizeof s.board[0]);
        memset(s.board[0], 0, sizeof s.board[0]);
        cleared++;
        y++;   /* la ligne descendue doit être testée à son tour */
    }
    static int const points[5] = { 0, 100, 300, 500, 800 };
    s.score += points[cleared] * s.level;
    s.lines += cleared;
    s.level = 1 + s.lines / 10;
    return cleared;
}

static int lock_piece(void)
{
    int c[4][2];
    blocs_cells(&s.cur, c);
    bool above = true;
    for(int i = 0; i < 4; i++) {
        s.board[c[i][1]][c[i][0]] = (uint8_t)(s.cur.type + 1);
        if(c[i][1] >= BLOCS_HIDDEN) above = false;
    }
    int n = blocs_clear_lines();
    /* Pièce posée entièrement dans la zone cachée : la pile déborde. */
    if(above && n == 0) { s.over = true; return 0; }
    spawn();
    return n;
}

bool blocs_move(int dx)
{
    struct blocs_piece p = s.cur;
    p.x += dx;
    if(!blocs_fits(&p)) return false;
    s.cur = p;
    return true;
}

bool blocs_rotate(int dir)
{
    static int const kicks[][2] = { {0, 0}, {-1, 0}, {1, 0}, {-2, 0}, {2, 0}, {0, -1} };
    for(size_t k = 0; k < sizeof kicks / sizeof *kicks; k++) {
        struct blocs_piece p = s.cur;
        p.rot = (p.rot + dir + 4) & 3;
        p.x += kicks[k][0];
        p.y += kicks[k][1];
        if(blocs_fits(&p)) {
            s.cur = p;
            return true;
        }
    }
    return false;
}

int blocs_hard_drop(void)
{
    int dist = 0;
    struct blocs_piece p = s.cur;
    p.y++;
    while(blocs_fits(&p)) {
        s.cur = p;
        p.y++;
        dist++;
    }
    s.score += 2 * dist;
    return lock_piece();
}

static void blocs_start(void)
{
    memset(&s, 0, sizeof s);
    s.level = 1;
    s.bag_pos = BLOCS_TYPES;
    s.next = bag_next();
    spawn();
    s.fall_next = blocs_fall_interval();
}

static void blocs_key(plus_key_t key, bool repeat)
{
    if(s.over) return;
    switch(key) {
    case PLUS_KEY_LEFT: blocs_move(-1); break;
    case PLUS_KEY_RIGHT: blocs_move(1); break;
    case PLUS_KEY_DOWN: {
        struct blocs_piece p = s.cur;
        p.y++;
        if(blocs_fits(&p)) { s.cur = p; s.score += 1; }
        else lock_piece();
        break;
    }
    case PLUS_KEY_UP:
    case PLUS_KEY_OK:
        if(!repeat) blocs_rotate(+1);
        break;
    case PLUS_KEY_ALPHA:
        if(!repeat) blocs_rotate(-1);
        break;
    case PLUS_KEY_EXE:
        if(!repeat) blocs_hard_drop();
        break;
    default:
        break;
    }
}

static bool blocs_step(uint32_t now)
{
    bool changed = false;
    while(!s.over && (int32_t)(now - s.fall_next) >= 0) {
        struct blocs_piece p = s.cur;
        p.y++;
        if(blocs_fits(&p)) s.cur = p;
        else lock_piece();
        s.fall_next += blocs_fall_interval();
        changed = true;
    }
    return changed;
}

/* Une case avec un léger relief. */
static void draw_cell(int x, int y, plus_color_t c, int size)
{
    plus_gfx_fill_rect(x, y, size, size, c);
    unsigned r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
    plus_color_t light = (plus_color_t)(((r + (31 - r) / 2) << 11) |
        ((g + (63 - g) / 2) << 5) | (b + (31 - b) / 2));
    plus_color_t dark = (plus_color_t)(((r / 2) << 11) | ((g / 2) << 5) | (b / 2));
    plus_gfx_hline(x, x + size - 1, y, light);
    plus_gfx_vline(x, y, y + size - 1, light);
    plus_gfx_hline(x, x + size - 1, y + size - 1, dark);
    plus_gfx_vline(x + size - 1, y, y + size - 1, dark);
}

static void draw_piece_box(int x, int y, int type)
{
    struct blocs_piece p = { type, 0, 0, 0 };
    int c[4][2];
    blocs_cells(&p, c);
    int n = shapes[type].n;
    int ox = x + (4 - n) * CELL / 2, oy = y + (type == 0 ? 0 : CELL / 2);
    for(int i = 0; i < 4; i++)
        draw_cell(ox + c[i][0] * CELL, oy + c[i][1] * CELL, colors[type], CELL);
}

static void blocs_draw(void)
{
    plus_color_t bg = PLUS_RGB(18, 22, 40), well = PLUS_RGB(8, 10, 22);
    plus_color_t grid = PLUS_RGB(22, 26, 44), frame = PLUS_RGB(90, 110, 170);
    plus_color_t text = PLUS_RGB(220, 228, 250), muted = PLUS_RGB(130, 142, 180);

    plus_gfx_clear(bg);
    game_hud("Blocs", s.score);

    int vis = BLOCS_H - BLOCS_HIDDEN;
    plus_gfx_fill_rect(OX, OY, BLOCS_W * CELL, vis * CELL, well);
    for(int x = 1; x < BLOCS_W; x++)
        plus_gfx_vline(OX + x * CELL, OY, OY + vis * CELL - 1, grid);
    plus_gfx_rect(OX - 2, OY - 2, BLOCS_W * CELL + 4, vis * CELL + 4, frame);

    for(int y = BLOCS_HIDDEN; y < BLOCS_H; y++)
        for(int x = 0; x < BLOCS_W; x++)
            if(s.board[y][x])
                draw_cell(OX + x * CELL, OY + (y - BLOCS_HIDDEN) * CELL,
                    colors[s.board[y][x] - 1], CELL);

    if(!s.over) {
        /* Fantôme : où la pièce tomberait. */
        struct blocs_piece g = s.cur, p = s.cur;
        p.y++;
        while(blocs_fits(&p)) { g = p; p.y++; }
        int c[4][2];
        blocs_cells(&g, c);
        for(int i = 0; i < 4; i++)
            if(c[i][1] >= BLOCS_HIDDEN)
                plus_gfx_rect(OX + c[i][0] * CELL, OY + (c[i][1] - BLOCS_HIDDEN) * CELL,
                    CELL, CELL, muted);
        blocs_cells(&s.cur, c);
        for(int i = 0; i < 4; i++)
            if(c[i][1] >= BLOCS_HIDDEN)
                draw_cell(OX + c[i][0] * CELL, OY + (c[i][1] - BLOCS_HIDDEN) * CELL,
                    colors[s.cur.type], CELL);
    }

    /* Panneau de gauche : score, lignes, niveau */
    int lx = PLUS_SAFE_X + 16;
    plus_text(lx, OY + 4, muted, plus_tr(PLUS_STR_SCORE));
    plus_textf(lx, OY + 16, text, "%ld", (long)s.score);
    plus_text(lx, OY + 40, muted, PLUS_TR("Lignes", "Lines"));
    plus_textf(lx, OY + 52, text, "%d", s.lines);
    plus_text(lx, OY + 76, muted, PLUS_TR("Niveau", "Level"));
    plus_textf(lx, OY + 88, text, "%d", s.level);

    /* Panneau de droite : pièce suivante et aide */
    int rx = OX + BLOCS_W * CELL + 20;
    plus_text(rx, OY + 4, muted, PLUS_TR("Suivante", "Next"));
    plus_gfx_rect(rx - 2, OY + 16, 4 * CELL + 8, 3 * CELL + 6, frame);
    draw_piece_box(rx + 2, OY + 20, s.next);
    plus_ui_text_wrap(rx, OY + 70, PLUS_SAFE_X + PLUS_SAFE_W - rx - 2, muted,
        PLUS_TR("← → bouger\n↓ descendre\n↑ OK tourner\nEXE lâcher",
                "← → move\n↓ down\n↑ OK rotate\nEXE drop"));
}

static int32_t blocs_score(void) { return s.score; }
static bool blocs_over(void) { return s.over; }

plus_game_t const game_blocs = {
    .save_id = "BLOCS",
    .name_fr = "Blocs", .name_en = "Blocks",
    .help_fr = "← → déplacer, ↓ accélérer, ↑ ou OK tourner, ALPHA tourner "
               "à l'envers, EXE lâcher. Remplis une ligne pour l'effacer.",
    .help_en = "← → move, ↓ speed up, ↑ or OK rotate, ALPHA rotate back, "
               "EXE drop. Fill a line to clear it.",
    .start = blocs_start, .key = blocs_key, .step = blocs_step,
    .draw = blocs_draw, .score = blocs_score, .over = blocs_over,
    .repeat_first_ms = 170, .repeat_next_ms = 50,
};
