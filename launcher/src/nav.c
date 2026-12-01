// Lanceur PlusOS : pile d'écrans, boucle principale et démarrage.
#include "lc.h"
#include <stdio.h>

#define STACK_MAX 8

static lc_screen_t const *stack[STACK_MAX];
static int depth = 0;
static int draw_index = -1;
static bool dirty = true;
static bool quit = false;

static int last_minute = -1;
static uint32_t fps_start = 0;
static int fps_frames = 0, fps_value = 0;
static uint32_t dev_refresh = 0;

plus_save_status_t lc_save_status = PLUS_SAVE_NEW;

/* --- Pile d'écrans --- */

static void leave_top(void)
{
    if(depth > 0 && stack[depth - 1]->leave) stack[depth - 1]->leave();
}

void nav_push(lc_screen_t const *s)
{
    if(depth >= STACK_MAX) {
        plus_log("Pile d'écrans pleine");
        return;
    }
    stack[depth++] = s;
    if(s->enter) s->enter();
    dirty = true;
}

void nav_pop(void)
{
    if(depth <= 1) return;   /* l'accueil reste toujours en bas */
    leave_top();
    depth--;
    dirty = true;
}

void nav_replace(lc_screen_t const *s)
{
    if(depth == 0) { nav_push(s); return; }
    leave_top();
    stack[depth - 1] = s;
    if(s->enter) s->enter();
    dirty = true;
}

void nav_home(void)
{
    while(depth > 1) {
        leave_top();
        depth--;
    }
    dirty = true;
}

lc_screen_t const *nav_top(void)
{
    return depth > 0 ? stack[depth - 1] : NULL;
}

int nav_depth(void)
{
    return depth;
}

void nav_draw_under(void)
{
    if(draw_index <= 0) return;
    draw_index--;
    stack[draw_index]->draw();
    draw_index++;
}

void nav_dirty(void)
{
    dirty = true;
}

void nav_quit(void)
{
    quit = true;
}

/* --- Barre du haut commune --- */

void lc_bar(char const *title)
{
    char right[40];
    int h, m;

    if(settings.dev_mode) {
        int32_t mem = plus_sys_mem_free();
        if(mem >= 0)
            snprintf(right, sizeof right, "%d fps  %ld Kio", launcher_fps(),
                (long)(mem >> 10));
        else
            snprintf(right, sizeof right, "%d fps  -- Kio", launcher_fps());
        plus_ui_bar(NULL, right);
    }
    else if(plus_sys_clock(&h, &m)) {
        snprintf(right, sizeof right, "%02d:%02d", h, m);
        last_minute = h * 60 + m;
        plus_ui_bar(NULL, right);
    }
    else {
        plus_ui_bar(NULL, NULL);
    }

    /* Petit logo : les cinq blocs du « + » de l'animation de démarrage. */
    int lx = PLUS_SAFE_X + 4, ly = 4;
    plus_gfx_fill_rect(lx + 4, ly, 3, 3, PLUS_RGB(240, 80, 90));
    plus_gfx_fill_rect(lx + 8, ly + 4, 3, 3, PLUS_RGB(250, 196, 60));
    plus_gfx_fill_rect(lx + 4, ly + 8, 3, 3, PLUS_RGB(70, 200, 120));
    plus_gfx_fill_rect(lx, ly + 4, 3, 3, PLUS_RGB(70, 150, 255));
    plus_gfx_fill_rect(lx + 4, ly + 4, 3, 3, PLUS_WHITE);
    if(title)
        plus_text(lx + 16, (PLUS_UI_BAR_H - PLUS_FONT_H) / 2 + 1, plus_ui_theme()->bar_fg, title);
}

/* --- Démarrage --- */

void launcher_init(bool safe_boot)
{
    depth = 0;
    quit = false;
    dirty = true;
    last_minute = -1;
    fps_start = plus_time_ms();
    fps_frames = fps_value = 0;
    plus_log_clear();
    plus_log("PlusOS %s, SDK %s", PLUSOS_VERSION, PLUS_SDK_VERSION);
    plus_log("%s, OS %s", plus_platform_name(), plus_sys_os_version());

    plus_save_set_file("PLUSOS.SAV");
    lc_save_status = plus_save_load();
    plus_log("Sauvegarde : état %d, %d sections", (int)lc_save_status,
        plus_save_count());
    config_load();

    if(safe_boot) {
        /* Démarrage sûr : réglages du lanceur seulement. Les sauvegardes des
           jeux ne sont pas touchées. */
        settings_defaults(&settings);
        bool ok = settings_save();
        plus_log("Démarrage sûr : réglages remis à zéro (%s)", ok ? "ok" : "erreur");
    }
    else {
        settings_load();
    }
    settings_apply();

    nav_push(&screen_home);

    if(safe_boot) {
        lc_message(PLUS_TR("Démarrage sûr", "Safe boot"),
            PLUS_TR("Les réglages de PlusOS ont été remis à zéro. "
                    "Les sauvegardes des jeux sont conservées.",
                    "PlusOS settings have been reset. "
                    "Game saves are kept."));
    }
    if(lc_save_status == PLUS_SAVE_PARTIAL) {
        lc_message(plus_tr(PLUS_STR_SAVE_CORRUPT),
            PLUS_TR("Une partie des sauvegardes est abîmée. Réglages > "
                    "Sauvegardes permet d'effacer seulement le jeu touché.",
                    "Part of the saved data is damaged. Settings > Saves "
                    "can reset only the affected game."));
    }
    else if(lc_save_status == PLUS_SAVE_BROKEN) {
        lc_message(plus_tr(PLUS_STR_SAVE_CORRUPT),
            PLUS_TR("Le fichier PLUSOS.SAV est illisible. Il n'a pas été "
                    "effacé : il sera remplacé à la prochaine sauvegarde.",
                    "PLUSOS.SAV cannot be read. It was not deleted: it will "
                    "be replaced at the next save."));
    }
    else if(lc_save_status == PLUS_SAVE_IO_ERROR) {
        lc_message(plus_tr(PLUS_STR_SAVE_ERROR),
            PLUS_TR("Impossible de lire PLUSOS.SAV.", "Cannot read PLUSOS.SAV."));
    }
    if(!plus_sys_os_tested()) {
        static char text[200];
        snprintf(text, sizeof text,
            PLUS_TR("Cette version d'OS (%s) n'a pas été testée avec "
                    "PlusOS. Tout devrait marcher, mais en cas de souci, "
                    "envoie une photo de l'écran.",
                    "This OS version (%s) has not been tested with PlusOS. "
                    "It should work; if not, please send a photo of the "
                    "screen."), plus_sys_os_version());
        lc_message(PLUS_TR("Attention", "Warning"), text);
    }

    if(settings.boot_anim) nav_push(&screen_boot);
}

void launcher_event(plus_event_t const *ev)
{
    lc_screen_t const *top = nav_top();
    if(!top) return;

    if(!top->raw_keys) {
        if(ev->type == PLUS_EV_UP) return;
        if(ev->key == PLUS_KEY_HOME) {
            if(ev->type != PLUS_EV_DOWN) return;
            if(depth > 1) nav_home();
            else nav_quit();
            return;
        }
    }
    top->key(ev);
    dirty = true;
}

int launcher_fps(void)
{
    return fps_value;
}

bool launcher_frame(void)
{
    lc_screen_t const *top = nav_top();
    if(!top) return false;
    uint32_t now = plus_time_ms();

    if(top->tick && top->tick(now)) dirty = true;

    /* L'heure de la barre change chaque minute. */
    int h, m;
    if(!settings.dev_mode && last_minute >= 0 && plus_sys_clock(&h, &m) &&
       h * 60 + m != last_minute)
        dirty = true;

    /* Images par seconde, mises à jour deux fois par seconde. */
    if(now - fps_start >= 1000) {
        fps_value = fps_frames;
        fps_frames = 0;
        fps_start = now;
    }
    if(settings.dev_mode && now - dev_refresh >= 500) {
        dev_refresh = now;
        dirty = true;
    }

    if(!dirty) return false;
    dirty = false;
    plus_gfx_clip_reset();
    draw_index = depth - 1;
    top->draw();
    draw_index = -1;
    plus_gfx_present();
    fps_frames++;
    return true;
}

bool launcher_done(void)
{
    return quit || depth == 0;
}

void launcher_run(bool safe_boot)
{
    plus_frame_set_fps(30);
    launcher_init(safe_boot);

    while(!launcher_done() && !plus_input_quit_requested()) {
        plus_event_t ev;
        while((ev = plus_input_next()).type != PLUS_EV_NONE) {
            /* Après une sortie d'urgence, plus aucune touche n'est traitée. */
            if(plus_input_quit_requested()) break;
            launcher_event(&ev);
            if(launcher_done()) break;
        }
        if(launcher_done() || plus_input_quit_requested()) break;
        launcher_frame();
        plus_frame_wait();
    }

    /* Retient la dernière catégorie, sauf en sortie d'urgence (rien n'est
       écrit dans ce cas). */
    if(!plus_emergency_requested()) settings_save_if_changed();
    while(depth > 0) {
        leave_top();
        depth--;
    }
}
