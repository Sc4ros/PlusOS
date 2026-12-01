// Lanceur PlusOS : liste des applis par catégorie et icônes (dessins
// originaux faits avec les primitives du SDK).
#include "lc.h"

/* --- Actions des tuiles de la catégorie Réglages --- */

static void toggle_lang(void)
{
    settings.lang = settings.lang == PLUS_LANG_FR ? PLUS_LANG_EN : PLUS_LANG_FR;
    settings_apply();
    settings_save();
}

static char const *value_lang(void)
{
    return settings.lang == PLUS_LANG_FR ? "Français" : "English";
}

static void next_theme(void)
{
    settings.theme = (uint8_t)theme_cycle(settings.theme, +1);
    settings_apply();
    settings_save();
}

static char const *value_theme(void)
{
    lc_theme_t const *t = theme_get(settings.theme);
    return PLUS_TR(t->name_fr, t->name_en);
}

static void toggle_anim(void)
{
    settings.boot_anim = !settings.boot_anim;
    settings_save();
}

static char const *value_anim(void)
{
    return settings.boot_anim ? plus_tr(PLUS_STR_YES) : plus_tr(PLUS_STR_NO);
}

static void open_snake(void)   { lc_open_game(&game_snake); }
static void open_2048(void)    { lc_open_game(&game_2048); }
static void open_blocs(void)   { lc_open_game(&game_blocs); }
static void open_mines(void)   { lc_open_game(&game_mines); }
static void open_morpion(void) { lc_open_game(&game_morpion); }
static void open_aligne4(void) { lc_open_game(&game_aligne4); }
static void open_bricks(void)  { lc_open_game(&game_bricks); }
static void open_pong(void)    { lc_open_game(&game_pong); }
static void open_envol(void)   { lc_open_game(&game_envol); }
static void open_sudoku(void)  { lc_open_game(&game_sudoku); }
static void open_memoire(void) { lc_open_game(&game_memoire); }
static void open_dedale(void)  { lc_open_game(&game_dedale); }
static void open_cubes(void)   { lc_open_game(&game_cubes); }
static void open_orbite(void)  { lc_open_game(&game_orbite); }
static void open_caisses(void) { lc_open_game(&game_caisses); }
static void open_solitaire(void) { lc_open_game(&game_solitaire); }
static void open_sauts(void) { lc_open_game(&game_sauts); }
/* tools/new_game.py : nouvelles fonctions ci-dessus */
static void open_demo(void)    { nav_push(&screen_demo); }
static void open_stars(void)   { nav_push(&screen_stars); }
static void open_about(void)   { nav_push(&screen_about); }
static void open_chrono(void)  { nav_push(&screen_chrono); }
static void open_timer(void)   { nav_push(&screen_timer); }
static void open_convert(void) { nav_push(&screen_convert); }
static void open_files(void)   { nav_push(&screen_files); }
static void open_code(void)    { nav_push(&screen_code); }
static void open_saves(void)   { nav_push(&screen_saves); }

static lc_app_t const apps[] = {
    { "Dédale 3D", "Maze 3D", CAT_GAMES, ICON_DEDALE, 0, open_dedale, NULL, &game_dedale },
    { "Cubes 3D", "Cubes 3D", CAT_GAMES, ICON_CUBES, 0, open_cubes, NULL, &game_cubes },
    { "Sauts", "Jumps", CAT_GAMES, ICON_SAUTS, 0, open_sauts, NULL, &game_sauts },
    { "Snake", "Snake", CAT_GAMES, ICON_SNAKE, 0, open_snake, NULL, &game_snake },
    { "2048", "2048", CAT_GAMES, ICON_2048, 0, open_2048, NULL, &game_2048 },
    { "Blocs", "Blocks", CAT_GAMES, ICON_BLOCS, 0, open_blocs, NULL, &game_blocs },
    { "Casse-briques", "Bricks", CAT_GAMES, ICON_BRICKS, 0, open_bricks, NULL, &game_bricks },
    { "Démineur", "Minesweeper", CAT_GAMES, ICON_MINES, 0, open_mines, NULL, &game_mines },
    { "Aligne 4", "Line 4", CAT_GAMES, ICON_ALIGNE4, 0, open_aligne4, NULL, &game_aligne4 },
    { "Morpion", "Tic-tac-toe", CAT_GAMES, ICON_MORPION, 0, open_morpion, NULL, &game_morpion },
    { "Raquettes", "Paddles", CAT_GAMES, ICON_PONG, 0, open_pong, NULL, &game_pong },
    { "Envol", "Glide", CAT_GAMES, ICON_ENVOL, 0, open_envol, NULL, &game_envol },
    { "Sudoku", "Sudoku", CAT_GAMES, ICON_SUDOKU, 0, open_sudoku, NULL, &game_sudoku },
    { "Mémoire", "Memory", CAT_GAMES, ICON_MEMOIRE, 0, open_memoire, NULL, &game_memoire },
    { "Orbite", "Orbit", CAT_GAMES, ICON_ORBITE, 0, open_orbite, NULL, &game_orbite },
    { "Caisses", "Crates", CAT_GAMES, ICON_CAISSES, 0, open_caisses, NULL, &game_caisses },
    { "Solitaire", "Solitaire", CAT_GAMES, ICON_SOLITAIRE, 0, open_solitaire, NULL, &game_solitaire },
    /* tools/new_game.py : nouvelles tuiles ci-dessus */
    { "Démo SDK", "SDK demo", CAT_GAMES, ICON_DEMO, 0, open_demo, NULL, NULL },
    { "Étoiles", "Stars", CAT_GAMES, ICON_STARS, LC_UNLOCK_BONUS, open_stars, NULL, NULL },
    { "Chronomètre", "Stopwatch", CAT_TOOLS, ICON_CHRONO, 0, open_chrono, NULL, NULL },
    { "Minuteur", "Timer", CAT_TOOLS, ICON_TIMER, 0, open_timer, NULL, NULL },
    { "Convertisseur", "Converter", CAT_TOOLS, ICON_CONVERT, 0, open_convert, NULL, NULL },
    { "Fichiers", "Files", CAT_TOOLS, ICON_FILES, 0, open_files, NULL, NULL },
    { "À propos", "About", CAT_TOOLS, ICON_INFO, 0, open_about, NULL, NULL },
    { "Langue", "Language", CAT_SETTINGS, ICON_LANG, 0, toggle_lang, value_lang, NULL },
    { "Thème", "Theme", CAT_SETTINGS, ICON_THEME, 0, next_theme, value_theme, NULL },
    { "Animations", "Animations", CAT_SETTINGS, ICON_ANIM, 0, toggle_anim, value_anim, NULL },
    { "Code", "Code", CAT_SETTINGS, ICON_CODE, 0, open_code, NULL, NULL },
    { "Sauvegardes", "Saves", CAT_SETTINGS, ICON_SAVE, 0, open_saves, NULL, NULL },
};

char const *cat_name(int cat)
{
    switch(cat) {
    case CAT_GAMES: return PLUS_TR("Jeux", "Games");
    case CAT_COURSES: return PLUS_TR("Cours", "Courses");
    case CAT_TOOLS: return PLUS_TR("Outils", "Tools");
    case CAT_SETTINGS: return plus_tr(PLUS_STR_SETTINGS);
    default: return "?";
    }
}

int catalog_list(int cat, lc_app_t const **out, int max)
{
    /* Les fiches de cours viennent de content/cours (courses_data.c). */
    if(cat == CAT_COURSES) return courses_list(out, max);
    int n = 0;
    for(size_t i = 0; i < sizeof apps / sizeof *apps; i++) {
        lc_app_t const *a = &apps[i];
        if(a->cat != cat) continue;
        if(a->unlock && !(settings.unlocked & a->unlock)) continue;
        if(a->game && config_hidden(a->game->save_id)) continue;
        if(n < max) out[n] = a;
        n++;
    }
    return n < max ? n : max;
}

lc_app_t const *catalog_find_game(plus_game_t const *g)
{
    for(size_t i = 0; i < sizeof apps / sizeof *apps; i++)
        if(apps[i].game == g) return &apps[i];
    return NULL;
}

/* --- Icônes : 32 x 24 pixels centrés sur (cx, cy) --- */

void icon_draw_scaled(int icon, int cx, int cy, int scale)
{
    /* L'icône est dessinée à taille normale dans un coin de l'écran, sur
       une couleur repère, puis recopiée en grand ; le coin est ensuite
       remis comme avant. Les pixels de la couleur repère sont transparents. */
    enum { W = 34, H = 26 };
    static plus_color_t saved[H][W], pix[H][W];
    plus_color_t const key = PLUS_RGB(255, 0, 254);
    if(scale < 1) scale = 1;

    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++) saved[y][x] = plus_gfx_get_pixel(x, y);
    plus_gfx_fill_rect(0, 0, W, H, key);
    icon_draw(icon, W / 2, H / 2, false);
    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++) pix[y][x] = plus_gfx_get_pixel(x, y);
    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++) plus_gfx_pixel(x, y, saved[y][x]);

    int ox = cx - W * scale / 2, oy = cy - H * scale / 2;
    for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++)
            if(pix[y][x] != key)
                plus_gfx_fill_rect(ox + x * scale, oy + y * scale, scale, scale, pix[y][x]);
}

static void triangle_right(int x, int y, int h, plus_color_t c)
{
    /* Triangle plein pointant vers la droite, de hauteur h. */
    for(int i = 0; i < h; i++) {
        int d = i < h / 2 ? i : h - 1 - i;
        plus_gfx_hline(x, x + d, y + i, c);
    }
}

void icon_draw(int icon, int cx, int cy, bool selected)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_color_t a = t->accent, fg = t->fg;
    plus_color_t white = PLUS_WHITE;
    int x = cx - 16, y = cy - 12;
    (void)selected;

    switch(icon) {
    case ICON_DEMO: {
        static plus_color_t const c[4] = {
            PLUS_RGB(230, 60, 60), PLUS_RGB(240, 200, 40),
            PLUS_RGB(60, 180, 80), PLUS_RGB(40, 116, 232) };
        for(int i = 0; i < 4; i++)
            plus_gfx_fill_rect(x + 4 + (i % 2) * 13, y + 1 + (i / 2) * 12, 11, 10, c[i]);
        break;
    }
    case ICON_STARS: {
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(16, 18, 40));
        static int const pts[][2] = { {4,4}, {26,3}, {9,18}, {28,20}, {20,9}, {3,13} };
        for(size_t i = 0; i < sizeof pts / sizeof *pts; i++)
            plus_gfx_pixel(x + pts[i][0], y + pts[i][1], white);
        plus_gfx_hline(x + 11, x + 19, y + 12, PLUS_RGB(255, 220, 80));
        plus_gfx_vline(x + 15, y + 8, y + 16, PLUS_RGB(255, 220, 80));
        plus_gfx_fill_rect(x + 14, y + 11, 3, 3, PLUS_RGB(255, 220, 80));
        break;
    }
    case ICON_INFO:
        plus_gfx_fill_circle(cx, cy, 11, a);
        plus_gfx_fill_rect(cx - 1, cy - 7, 3, 3, t->accent_fg);
        plus_gfx_fill_rect(cx - 1, cy - 2, 3, 9, t->accent_fg);
        break;
    case ICON_LANG: {
        plus_gfx_fill_rect(x + 2, y + 2, 28, 16, a);
        triangle_right(x + 8, y + 18, 6, a);
        struct plus_text_style st = { t->accent_fg, PLUS_NONE, PLUS_ALIGN_CENTER, 1 };
        plus_text_ex(cx, y + 6, &st, settings.lang == PLUS_LANG_FR ? "FR" : "EN");
        break;
    }
    case ICON_THEME:
        plus_gfx_fill_circle(cx, cy, 11, t->panel_sel);
        plus_gfx_circle(cx, cy, 11, fg);
        plus_gfx_fill_circle(cx - 5, cy - 4, 3, PLUS_RGB(230, 60, 60));
        plus_gfx_fill_circle(cx + 4, cy - 5, 3, PLUS_RGB(240, 200, 40));
        plus_gfx_fill_circle(cx + 5, cy + 4, 3, PLUS_RGB(40, 116, 232));
        plus_gfx_fill_circle(cx - 3, cy + 5, 2, t->bg);
        break;
    case ICON_ANIM:
        plus_gfx_rect(x + 2, y + 1, 28, 22, fg);
        triangle_right(x + 12, y + 5, 15, a);
        break;
    case ICON_CODE:
        /* Cadenas */
        plus_gfx_circle(cx, cy - 4, 7, fg);
        plus_gfx_circle(cx, cy - 4, 6, fg);
        plus_gfx_fill_rect(cx - 10, cy - 2, 21, 14, a);
        plus_gfx_fill_rect(cx - 1, cy + 2, 3, 6, t->accent_fg);
        break;
    case ICON_SAVE:
        /* Disquette */
        plus_gfx_fill_rect(x + 6, y, 21, 24, a);
        plus_gfx_fill_rect(x + 10, y + 2, 13, 8, t->accent_fg);
        plus_gfx_fill_rect(x + 18, y + 3, 3, 6, a);
        plus_gfx_fill_rect(x + 9, y + 14, 15, 8, t->panel);
        break;
    case ICON_KEYS:
        plus_gfx_rect(x, y + 3, 32, 18, fg);
        for(int r = 0; r < 3; r++)
            for(int c = 0; c < 6; c++)
                plus_gfx_fill_rect(x + 3 + c * 5, y + 6 + r * 5, 3, 3, a);
        break;
    case ICON_SCREEN: {
        plus_gfx_rect(x, y, 32, 20, fg);
        static plus_color_t const bars[5] = {
            PLUS_RGB(230, 60, 60), PLUS_RGB(240, 200, 40), PLUS_RGB(60, 180, 80),
            PLUS_RGB(40, 116, 232), PLUS_WHITE };
        for(int i = 0; i < 5; i++)
            plus_gfx_fill_rect(x + 2 + i * 6, y + 2, 6, 16, bars[i]);
        plus_gfx_fill_rect(cx - 5, y + 21, 11, 3, fg);
        break;
    }
    case ICON_SNAKE: {
        /* Serpent en S sur fond d'herbe, avec une baie */
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(28, 50, 38));
        plus_color_t g = PLUS_RGB(120, 220, 110);
        plus_gfx_fill_rect(x + 3, y + 4, 20, 4, g);
        plus_gfx_fill_rect(x + 19, y + 4, 4, 10, g);
        plus_gfx_fill_rect(x + 7, y + 10, 16, 4, g);
        plus_gfx_fill_rect(x + 7, y + 10, 4, 10, g);
        plus_gfx_fill_rect(x + 7, y + 16, 14, 4, PLUS_RGB(180, 250, 120));
        plus_gfx_fill_circle(x + 27, y + 18, 3, PLUS_RGB(240, 70, 80));
        break;
    }
    case ICON_2048: {
        static plus_color_t const c[4] = {
            PLUS_RGB(204, 222, 255), PLUS_RGB(90, 160, 250),
            PLUS_RGB(160, 80, 210), PLUS_RGB(240, 190, 40) };
        plus_gfx_fill_rect(x + 4, y, 24, 24, PLUS_RGB(160, 176, 204));
        for(int i = 0; i < 4; i++)
            plus_gfx_fill_rect(x + 6 + (i % 2) * 11, y + 2 + (i / 2) * 11, 9, 9, c[i]);
        break;
    }
    case ICON_BLOCS: {
        plus_gfx_fill_rect(x + 4, y, 24, 24, PLUS_RGB(8, 10, 22));
        static int const cells[][2] = {
            {0, 3}, {1, 3}, {2, 3}, {4, 3}, {5, 3}, {0, 2}, {4, 2}, {5, 2},
            {2, 0}, {3, 0}, {3, 1}, {3, 2} };
        for(size_t i = 0; i < sizeof cells / sizeof *cells; i++)
            plus_gfx_fill_rect(x + 5 + cells[i][0] * 4, y + 6 + cells[i][1] * 4 + 1, 3, 3,
                i >= 8 ? PLUS_RGB(250, 190, 60) : PLUS_RGB(90, 150, 250));
        break;
    }
    case ICON_MINES: {
        /* Grille avec une mine et un drapeau */
        plus_color_t cl = PLUS_RGB(110, 150, 210), op = PLUS_RGB(232, 238, 246);
        for(int i = 0; i < 12; i++) {
            int gx = x + 4 + (i % 4) * 6, gy = y + 3 + (i / 4) * 6;
            plus_gfx_fill_rect(gx, gy, 5, 5, (i == 5 || i == 6 || i == 9) ? op : cl);
        }
        plus_gfx_fill_circle(x + 13, y + 11, 2, PLUS_RGB(30, 30, 40));
        plus_gfx_vline(x + 23, y + 3, y + 8, PLUS_RGB(30, 30, 40));
        plus_gfx_fill_rect(x + 24, y + 3, 3, 3, PLUS_RGB(230, 60, 70));
        plus_gfx_fill_rect(x + 21, y + 21, 1, 1, cl);
        break;
    }
    case ICON_MORPION:
        plus_gfx_fill_rect(x + 14, y + 1, 2, 22, fg);
        plus_gfx_fill_rect(x + 21, y + 1, 2, 22, fg);
        plus_gfx_fill_rect(x + 7, y + 8, 22, 2, fg);
        plus_gfx_fill_rect(x + 7, y + 15, 22, 2, fg);
        plus_gfx_line(x + 8, y + 2, x + 12, y + 6, PLUS_RGB(60, 130, 240));
        plus_gfx_line(x + 8, y + 6, x + 12, y + 2, PLUS_RGB(60, 130, 240));
        plus_gfx_circle(x + 18, y + 12, 2, PLUS_RGB(240, 90, 100));
        plus_gfx_line(x + 24, y + 18, x + 28, y + 22, PLUS_RGB(60, 130, 240));
        plus_gfx_line(x + 24, y + 22, x + 28, y + 18, PLUS_RGB(60, 130, 240));
        break;
    case ICON_ALIGNE4:
        plus_gfx_fill_rect(x + 3, y + 2, 26, 22, PLUS_RGB(40, 90, 190));
        for(int r = 0; r < 3; r++)
            for(int c = 0; c < 4; c++) {
                plus_color_t pc = PLUS_RGB(16, 24, 48);
                if(r == 2 && c < 3) pc = PLUS_RGB(240, 90, 90);
                if(r == 1 && c == 1) pc = PLUS_RGB(250, 196, 60);
                if(r == 2 && c == 3) pc = PLUS_RGB(250, 196, 60);
                plus_gfx_fill_circle(x + 7 + c * 6, y + 7 + r * 7, 2, pc);
            }
        break;
    case ICON_BRICKS: {
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(14, 18, 34));
        static plus_color_t const bc[3] = {
            PLUS_RGB(240, 80, 90), PLUS_RGB(250, 200, 60), PLUS_RGB(80, 140, 250) };
        for(int r = 0; r < 3; r++)
            for(int c = 0; c < 4; c++)
                if(!(r == 2 && c == 1))
                    plus_gfx_fill_rect(x + 2 + c * 7, y + 2 + r * 4, 6, 3, bc[r]);
        plus_gfx_fill_rect(x + 14, y + 15, 3, 3, PLUS_WHITE);
        plus_gfx_fill_rect(x + 10, y + 20, 12, 2, PLUS_RGB(220, 230, 255));
        break;
    }
    case ICON_PONG:
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(10, 30, 40));
        for(int k = 2; k < 22; k += 5) plus_gfx_vline(x + 16, y + k, y + k + 2, PLUS_RGB(40, 90, 100));
        plus_gfx_fill_rect(x + 3, y + 5, 3, 10, PLUS_RGB(90, 230, 200));
        plus_gfx_fill_rect(x + 26, y + 10, 3, 10, PLUS_RGB(220, 250, 240));
        plus_gfx_fill_rect(x + 19, y + 7, 3, 3, PLUS_WHITE);
        break;
    case ICON_ENVOL:
        for(int k = 0; k < 24; k++)
            plus_gfx_hline(x, x + 31, y + k, PLUS_RGB(90 + k * 6, 90 + k * 3, 170 - k));
        plus_gfx_fill_rect(x + 22, y, 6, 8, PLUS_RGB(240, 236, 250));
        plus_gfx_fill_rect(x + 22, y + 15, 6, 9, PLUS_RGB(60, 50, 90));
        for(int i = 0; i < 12; i++) {
            int h = (12 - i) * 4 / 12;
            plus_gfx_vline(x + 5 + i, y + 12 - h, y + 12, PLUS_WHITE);
        }
        break;
    case ICON_SUDOKU: {
        plus_gfx_fill_rect(x + 4, y, 24, 24, PLUS_WHITE);
        plus_gfx_rect(x + 4, y, 24, 24, PLUS_RGB(50, 60, 90));
        plus_gfx_vline(x + 12, y, y + 23, PLUS_RGB(50, 60, 90));
        plus_gfx_vline(x + 20, y, y + 23, PLUS_RGB(50, 60, 90));
        plus_gfx_hline(x + 4, x + 27, y + 8, PLUS_RGB(50, 60, 90));
        plus_gfx_hline(x + 4, x + 27, y + 16, PLUS_RGB(50, 60, 90));
        plus_text(x + 6, y + 0, PLUS_RGB(30, 36, 60), "5");
        plus_text(x + 22, y + 8, PLUS_RGB(50, 110, 230), "3");
        plus_text(x + 14, y + 16, PLUS_RGB(30, 36, 60), "9");
        break;
    }
    case ICON_MEMOIRE:
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(20, 18, 34));
        plus_gfx_fill_rect(x + 12, y + 1, 9, 7, PLUS_RGB(255, 110, 120));
        plus_gfx_fill_rect(x + 22, y + 9, 9, 7, PLUS_RGB(35, 70, 130));
        plus_gfx_fill_rect(x + 12, y + 17, 9, 7, PLUS_RGB(130, 100, 30));
        plus_gfx_fill_rect(x + 2, y + 9, 9, 7, PLUS_RGB(110, 230, 150));
        break;
    case ICON_COURSE_MATH: {
        /* Cahier : repère et courbe */
        plus_gfx_fill_round_rect(x + 3, y, 26, 24, 3, PLUS_WHITE);
        plus_gfx_round_rect(x + 3, y, 26, 24, 3, PLUS_RGB(60, 110, 200));
        plus_gfx_hline(x + 6, x + 26, y + 18, PLUS_RGB(140, 150, 170));
        plus_gfx_vline(x + 9, y + 3, y + 21, PLUS_RGB(140, 150, 170));
        int px = x + 9, py = y + 17;
        for(int i = 0; i <= 16; i++) {
            int qx = x + 9 + i, qy = y + 17 - (i * i) / 20;
            plus_gfx_line(px, py, qx, qy, PLUS_RGB(230, 80, 90));
            px = qx; py = qy;
        }
        break;
    }
    case ICON_COURSE_PHYS: {
        /* Pomme qui tombe et vecteur poids */
        plus_gfx_fill_round_rect(x + 3, y, 26, 24, 3, PLUS_WHITE);
        plus_gfx_round_rect(x + 3, y, 26, 24, 3, PLUS_RGB(60, 110, 200));
        plus_gfx_fill_circle(x + 13, y + 9, 4, PLUS_RGB(230, 70, 80));
        plus_gfx_vline(x + 13, y + 3, y + 5, PLUS_RGB(110, 80, 50));
        plus_gfx_vline(x + 22, y + 5, y + 18, PLUS_RGB(60, 110, 200));
        plus_gfx_line(x + 19, y + 15, x + 22, y + 19, PLUS_RGB(60, 110, 200));
        plus_gfx_line(x + 25, y + 15, x + 22, y + 19, PLUS_RGB(60, 110, 200));
        plus_gfx_hline(x + 6, x + 26, y + 21, PLUS_RGB(110, 170, 90));
        break;
    }
    case ICON_CHRONO:
        /* Chronomètre : cadran, bouton et aiguille */
        plus_gfx_fill_rect(cx - 2, y, 5, 3, fg);
        plus_gfx_fill_circle(cx, cy + 2, 10, PLUS_WHITE);
        plus_gfx_circle(cx, cy + 2, 10, a);
        plus_gfx_circle(cx, cy + 2, 9, a);
        plus_gfx_line(cx, cy + 2, cx + 5, cy - 3, PLUS_RGB(230, 70, 80));
        plus_gfx_vline(cx, cy - 6, cy + 2, fg);
        break;
    case ICON_TIMER:
        /* Sablier */
        plus_gfx_fill_rect(cx - 9, y, 19, 3, fg);
        plus_gfx_fill_rect(cx - 9, y + 21, 19, 3, fg);
        for(int i = 0; i < 9; i++) {
            plus_gfx_hline(cx - 7 + i * 7 / 9, cx + 7 - i * 7 / 9, y + 3 + i, PLUS_RGB(220, 230, 250));
            plus_gfx_hline(cx - i * 7 / 9, cx + i * 7 / 9, y + 12 + i, PLUS_RGB(220, 230, 250));
        }
        for(int i = 5; i < 9; i++)
            plus_gfx_hline(cx - i * 7 / 9 + 1, cx + i * 7 / 9 - 1, y + 12 + i, PLUS_RGB(240, 190, 60));
        plus_gfx_vline(cx, y + 10, y + 16, PLUS_RGB(240, 190, 60));
        break;
    case ICON_CONVERT:
        /* Deux flèches opposées entre deux unités */
        plus_gfx_fill_round_rect(x + 2, y + 2, 12, 20, 3, a);
        plus_gfx_fill_round_rect(x + 18, y + 2, 12, 20, 3, PLUS_RGB(240, 150, 60));
        plus_gfx_hline(x + 10, x + 22, cy - 3, fg);
        plus_gfx_line(x + 19, cy - 6, x + 22, cy - 3, fg);
        plus_gfx_hline(x + 10, x + 22, cy + 3, fg);
        plus_gfx_line(x + 13, cy + 6, x + 10, cy + 3, fg);
        break;
    case ICON_FILES:
        /* Dossier avec une feuille */
        plus_gfx_fill_round_rect(x + 3, y + 2, 12, 6, 2, PLUS_RGB(230, 170, 50));
        plus_gfx_fill_round_rect(x + 3, y + 5, 26, 18, 3, PLUS_RGB(250, 200, 80));
        plus_gfx_fill_rect(x + 9, y + 2, 14, 10, PLUS_WHITE);
        plus_gfx_hline(x + 11, x + 20, y + 5, PLUS_RGB(150, 160, 180));
        plus_gfx_hline(x + 11, x + 18, y + 8, PLUS_RGB(150, 160, 180));
        plus_gfx_fill_round_rect(x + 3, y + 10, 26, 13, 3, PLUS_RGB(250, 200, 80));
        break;
    case ICON_DEDALE:
        /* Couloir en perspective, portail violet au fond */
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(20, 20, 36));
        for(int i = 0; i < 10; i++) {
            plus_color_t w = plus_color_mix(PLUS_RGB(150, 150, 165), PLUS_RGB(20, 20, 36), i * 22);
            plus_gfx_vline(x + i, y + i, y + 23 - i, w);
            plus_gfx_vline(x + 31 - i, y + i, y + 23 - i, w);
        }
        plus_gfx_fill_rect(x + 10, y + 12, 12, 2, PLUS_RGB(70, 60, 50));
        plus_gfx_fill_rect(x + 13, y + 7, 6, 7, PLUS_RGB(180, 90, 255));
        plus_gfx_fill_rect(x + 14, y + 8, 4, 5, PLUS_RGB(240, 200, 255));
        break;
    case ICON_CUBES: {
        /* Cube en perspective : dessus d'herbe, côtés de terre */
        int ox = cx, oy = y + 2;
        for(int i = 0; i < 8; i++) {
            plus_gfx_hline(ox - 2 * i, ox + 2 * i, oy + i, PLUS_RGB(96, 176, 72));
            plus_gfx_hline(ox - 14 + 2 * i, ox + 14 - 2 * i, oy + 8 + i, PLUS_RGB(96, 176, 72));
        }
        for(int i = 0; i < 12; i++) {
            plus_gfx_hline(ox - 15, ox - 1, oy + 8 + i + (i < 0 ? 0 : 0), plus_color_mix(PLUS_RGB(134, 96, 62), PLUS_BLACK, 20));
            plus_gfx_hline(ox, ox + 15, oy + 8 + i, PLUS_RGB(134, 96, 62));
        }
        for(int i = 0; i < 8; i++) {
            plus_gfx_hline(ox - 15 + 2 * i, ox - 1, oy + 8 + i, PLUS_RGB(96, 176, 72));
            plus_gfx_hline(ox, ox + 15 - 2 * i, oy + 8 + i, PLUS_RGB(96, 176, 72));
        }
        plus_gfx_vline(ox, oy + 8, oy + 21, PLUS_RGB(60, 40, 30));
        break;
    }
    case ICON_ORBITE:
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(6, 8, 22));
        plus_gfx_pixel(x + 4, y + 4, PLUS_WHITE);
        plus_gfx_pixel(x + 27, y + 8, PLUS_WHITE);
        plus_gfx_fill_round_rect(x + 5, y + 4, 10, 4, 2, PLUS_RGB(240, 90, 120));
        plus_gfx_fill_round_rect(x + 18, y + 4, 10, 4, 2, PLUS_RGB(90, 170, 250));
        plus_gfx_fill_rect(x + 15, y + 11, 2, 4, PLUS_RGB(255, 240, 120));
        for(int i = 0; i < 6; i++) plus_gfx_hline(cx - i, cx + i, y + 17 + i, PLUS_RGB(220, 230, 255));
        break;
    case ICON_CAISSES:
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(222, 212, 190));
        plus_gfx_fill_round_rect(x + 3, y + 7, 12, 12, 2, PLUS_RGB(200, 140, 70));
        plus_gfx_rect(x + 5, y + 9, 8, 8, PLUS_RGB(130, 90, 40));
        plus_gfx_circle(x + 24, y + 13, 4, PLUS_RGB(220, 70, 80));
        plus_gfx_fill_circle(x + 24, y + 13, 1, PLUS_RGB(220, 70, 80));
        plus_gfx_fill_rect(x, y, 32, 3, PLUS_RGB(120, 100, 140));
        plus_gfx_fill_rect(x, y + 21, 32, 3, PLUS_RGB(120, 100, 140));
        break;
    case ICON_SOLITAIRE:
        plus_gfx_fill_rect(x, y, 32, 24, PLUS_RGB(20, 120, 76));
        plus_gfx_fill_round_rect(x + 3, y + 3, 14, 19, 2, PLUS_WHITE);
        plus_text(x + 5, y + 5, PLUS_RGB(30, 30, 40), "♠");
        plus_gfx_fill_round_rect(x + 14, y + 2, 14, 19, 2, PLUS_WHITE);
        plus_gfx_round_rect(x + 14, y + 2, 14, 19, 2, PLUS_RGB(150, 156, 170));
        plus_text(x + 18, y + 8, PLUS_RGB(210, 40, 50), "♥");
        break;
    case ICON_SAUTS:
        plus_gfx_gradient_v(x, y, 32, 24, PLUS_RGB(110, 180, 245), PLUS_RGB(205, 235, 255));
        plus_gfx_fill_rect(x, y + 18, 13, 6, PLUS_RGB(160, 110, 70));
        plus_gfx_fill_rect(x, y + 17, 13, 2, PLUS_RGB(90, 190, 80));
        plus_gfx_fill_rect(x + 20, y + 14, 12, 10, PLUS_RGB(160, 110, 70));
        plus_gfx_fill_rect(x + 20, y + 13, 12, 2, PLUS_RGB(90, 190, 80));
        plus_gfx_fill_round_rect(x + 12, y + 4, 8, 8, 2, PLUS_RGB(60, 200, 200));
        plus_gfx_hline(x + 12, x + 19, y + 9, PLUS_RGB(250, 190, 50));
        plus_gfx_fill_rect(x + 9, y + 8, 3, 2, PLUS_RGB(250, 190, 50));
        plus_gfx_fill_rect(x + 17, y + 6, 2, 2, PLUS_WHITE);
        plus_gfx_fill_round_rect(x + 25, y + 3, 5, 6, 2, PLUS_RGB(250, 205, 60));
        break;
    default:
        plus_gfx_rect(x, y, 32, 24, fg);
        break;
    }
}
