// Lanceur PlusOS : thèmes de couleurs (palettes originales).
#include "lc.h"

static lc_theme_t const themes[] = {
    { "Clair", "Light", false, {
        .bg = PLUS_RGB(244, 246, 250), .fg = PLUS_RGB(24, 28, 40),
        .muted = PLUS_RGB(110, 118, 136), .accent = PLUS_RGB(40, 116, 232),
        .accent_fg = PLUS_WHITE, .bar_bg = PLUS_RGB(28, 40, 72),
        .bar_fg = PLUS_WHITE, .panel = PLUS_WHITE,
        .panel_sel = PLUS_RGB(220, 232, 252), .border = PLUS_RGB(200, 206, 218),
        .danger = PLUS_RGB(208, 48, 48) } },
    { "Sombre", "Dark", false, {
        .bg = PLUS_RGB(18, 20, 28), .fg = PLUS_RGB(232, 236, 244),
        .muted = PLUS_RGB(140, 148, 168), .accent = PLUS_RGB(96, 160, 255),
        .accent_fg = PLUS_RGB(10, 14, 24), .bar_bg = PLUS_RGB(8, 10, 16),
        .bar_fg = PLUS_RGB(232, 236, 244), .panel = PLUS_RGB(32, 36, 48),
        .panel_sel = PLUS_RGB(44, 60, 96), .border = PLUS_RGB(60, 66, 84),
        .danger = PLUS_RGB(255, 96, 96) } },
    { "Rétro", "Retro", false, {
        .bg = PLUS_RGB(16, 32, 16), .fg = PLUS_RGB(120, 248, 120),
        .muted = PLUS_RGB(64, 160, 64), .accent = PLUS_RGB(120, 248, 120),
        .accent_fg = PLUS_RGB(16, 32, 16), .bar_bg = PLUS_RGB(8, 20, 8),
        .bar_fg = PLUS_RGB(120, 248, 120), .panel = PLUS_RGB(24, 48, 24),
        .panel_sel = PLUS_RGB(40, 88, 40), .border = PLUS_RGB(48, 112, 48),
        .danger = PLUS_RGB(248, 200, 64) } },
    /* Thèmes cachés, débloqués dans le menu secret. */
    { "Néon", "Neon", true, {
        .bg = PLUS_RGB(12, 4, 24), .fg = PLUS_RGB(240, 232, 255),
        .muted = PLUS_RGB(160, 120, 200), .accent = PLUS_RGB(255, 64, 200),
        .accent_fg = PLUS_RGB(12, 4, 24), .bar_bg = PLUS_RGB(32, 8, 56),
        .bar_fg = PLUS_RGB(64, 240, 255), .panel = PLUS_RGB(28, 12, 48),
        .panel_sel = PLUS_RGB(72, 24, 96), .border = PLUS_RGB(64, 240, 255),
        .danger = PLUS_RGB(255, 200, 64) } },
    { "Papier", "Paper", true, {
        .bg = PLUS_RGB(246, 238, 220), .fg = PLUS_RGB(64, 44, 24),
        .muted = PLUS_RGB(140, 112, 80), .accent = PLUS_RGB(176, 88, 40),
        .accent_fg = PLUS_RGB(255, 248, 236), .bar_bg = PLUS_RGB(104, 64, 32),
        .bar_fg = PLUS_RGB(255, 248, 236), .panel = PLUS_RGB(255, 250, 238),
        .panel_sel = PLUS_RGB(240, 216, 184), .border = PLUS_RGB(208, 184, 150),
        .danger = PLUS_RGB(184, 40, 40) } },
};

#define THEME_COUNT ((int)(sizeof themes / sizeof *themes))

int theme_count(void)
{
    return THEME_COUNT;
}

lc_theme_t const *theme_get(int index)
{
    if(index < 0 || index >= THEME_COUNT) index = 0;
    return &themes[index];
}

bool theme_available(int index)
{
    if(index < 0 || index >= THEME_COUNT) return false;
    return !themes[index].hidden || (settings.unlocked & LC_UNLOCK_THEMES);
}

int theme_cycle(int index, int dir)
{
    for(int i = 1; i <= THEME_COUNT; i++) {
        int j = ((index + dir * i) % THEME_COUNT + THEME_COUNT) % THEME_COUNT;
        if(theme_available(j)) return j;
    }
    return 0;
}
