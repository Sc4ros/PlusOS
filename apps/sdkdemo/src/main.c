// Démo PlusSDK : le même main() pour la calculatrice (.g3a) et le PC (SDL2).
// Le code n'utilise que <plus/plus.h>.
#include <plus/plus.h>
#include <stdio.h>
#include "scene.h"

#define SAVE_ID "SDKDEMO"
#define SAVE_VERSION 1

static void load_counter(struct demo_state *st)
{
    plus_save_status_t s = plus_save_load();
    int32_t value = 0;
    long n = plus_save_get(SAVE_ID, &value, sizeof value, NULL);
    if(n == (long)sizeof value) st->counter = (int)value;

    if(s == PLUS_SAVE_PARTIAL || s == PLUS_SAVE_BROKEN)
        st->status = plus_tr(PLUS_STR_SAVE_CORRUPT);
}

static void save_counter(struct demo_state *st)
{
    /* Un int32_t copié tel quel : le format de la section appartient au jeu.
       Ici on accepte de dépendre de l'ordre des octets de la machine. */
    int32_t value = st->counter;
    bool ok = plus_save_put(SAVE_ID, SAVE_VERSION, &value, sizeof value) &&
              plus_save_commit() == PLUS_SAVE_OK;
    st->status = ok ? PLUS_TR("Sauvegardé.", "Saved.") : plus_tr(PLUS_STR_SAVE_ERROR);
}

int main(void)
{
    if(!plus_init()) return 1;
    plus_frame_set_fps(30);

    struct demo_state st;
    scene_init(&st);
    load_counter(&st);

    bool running = true;
    while(running && !plus_input_quit_requested()) {
        plus_event_t ev;
        while((ev = plus_input_next()).type != PLUS_EV_NONE) {
            if(ev.type == PLUS_EV_UP) continue;
            if(ev.key == PLUS_KEY_EXE) { save_counter(&st); continue; }
            if(ev.type == PLUS_EV_DOWN && st.status) st.status = NULL;
            if(!scene_key(&st, ev.key)) running = false;
        }
        scene_draw(&st);
        plus_gfx_present();
        st.frame++;
        st.frame_ms = plus_frame_wait();
    }

    plus_quit();
    return 0;
}
