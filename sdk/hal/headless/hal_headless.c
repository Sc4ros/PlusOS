// PlusSDK : HAL sans fenêtre, pour les tests et les captures d'écran.
//
// - framebuffer en mémoire ;
// - clavier scripté avec plus_headless_push_key() ;
// - horloge simulée : elle n'avance que par plus_time_sleep_ms(), hal_idle()
//   (1 ms) ou plus_headless_advance() ; les tests sont donc déterministes ;
// - fichiers dans un dossier choisi (par défaut le dossier courant).
#include "headless.h"
#include "../../src/hal.h"
#include "../pc_list.h"
#include <stdio.h>
#include <string.h>

#define QUEUE_SIZE 128

static plus_color_t fb[PLUS_W * PLUS_H];
static struct hal_key_event queue[QUEUE_SIZE];
static int q_head = 0, q_len = 0;
static uint32_t clock_ms = 0;
static uint32_t idle_limit_ms = 60u * 60u * 1000u;
static uint32_t idle_ms = 0;
static unsigned present_count = 0;
static char data_dir[400] = ".";
static bool held[PLUS_KEY_COUNT];
static bool emergency_exit = false;

bool hal_init(void)
{
    memset(fb, 0, sizeof fb);
    q_head = q_len = 0;
    idle_ms = 0;
    present_count = 0;
    memset(held, 0, sizeof held);
    emergency_exit = false;
    return true;
}

void hal_quit(void) {}

plus_platform_t hal_platform(void) { return PLUS_PLATFORM_HEADLESS; }
char const *hal_platform_name(void) { return "PC (tests)"; }

plus_color_t *hal_framebuffer(void) { return fb; }
void hal_present(void) { present_count++; }

bool hal_poll_key(struct hal_key_event *ev)
{
    if(q_len == 0) return false;
    *ev = queue[q_head];
    q_head = (q_head + 1) % QUEUE_SIZE;
    q_len--;
    idle_ms = 0;
    return true;
}

void hal_idle(void)
{
    clock_ms += 1;
    idle_ms += 1;
}

bool hal_quit_requested(void)
{
    /* Évite qu'un test attende une touche sans fin. */
    return emergency_exit || (q_len == 0 && idle_ms >= idle_limit_ms);
}

uint32_t hal_time_ms(void) { return clock_ms; }
/* Une pause compte comme du temps sans touche. */
void hal_sleep_ms(uint32_t ms) { clock_ms += ms; idle_ms += ms; }

bool hal_fs_path(char const *name, char *out, size_t out_size)
{
    int n = snprintf(out, out_size, "%s/%s", data_dir, name);
    return n > 0 && (size_t)n < out_size;
}

bool hal_key_held(plus_key_t key)
{
    int k = (int)key;
    return k > 0 && k < PLUS_KEY_COUNT && held[k];
}

void hal_emergency_exit(void) { emergency_exit = true; }

/* Pas d'horloge murale : les captures restent identiques d'un jour à l'autre. */
bool hal_clock(int *hours, int *minutes)
{
    (void)hours;
    (void)minutes;
    return false;
}

int32_t hal_mem_free(void) { return -1; }
char const *hal_os_version(void) { return "PC"; }

/* --- Fonctions réservées aux tests --- */

void plus_headless_push_key(plus_key_t key, bool down)
{
    int k = (int)key;
    if(k > 0 && k < PLUS_KEY_COUNT) held[k] = down;
    if(q_len == QUEUE_SIZE) return;
    queue[(q_head + q_len) % QUEUE_SIZE] = (struct hal_key_event){ key, down };
    q_len++;
}

void plus_headless_tap(plus_key_t key)
{
    plus_headless_push_key(key, true);
    plus_headless_push_key(key, false);
}

void plus_headless_advance(uint32_t ms) { clock_ms += ms; }

void plus_headless_set_idle_limit(uint32_t ms) { idle_limit_ms = ms; }

void plus_headless_set_data_dir(char const *dir)
{
    snprintf(data_dir, sizeof data_dir, "%s", dir);
}

unsigned plus_headless_present_count(void) { return present_count; }

uint32_t plus_headless_fb_crc(void)
{
    /* CRC32 des pixels en petit-boutiste : même valeur sur toute machine. */
    uint8_t bytes[2 * PLUS_W];
    uint32_t crc = 0;
    for(int y = 0; y < PLUS_H; y++) {
        for(int x = 0; x < PLUS_W; x++) {
            bytes[2 * x] = fb[y * PLUS_W + x] & 0xff;
            bytes[2 * x + 1] = fb[y * PLUS_W + x] >> 8;
        }
        crc = plus_crc32(crc, bytes, sizeof bytes);
    }
    return crc;
}

bool plus_headless_write_ppm(char const *path, int scale)
{
    if(scale < 1) scale = 1;
    FILE *fp = fopen(path, "wb");
    if(!fp) return false;
    fprintf(fp, "P6\n%d %d\n255\n", PLUS_W * scale, PLUS_H * scale);
    for(int y = 0; y < PLUS_H * scale; y++) {
        for(int x = 0; x < PLUS_W * scale; x++) {
            plus_color_t c = fb[(y / scale) * PLUS_W + x / scale];
            unsigned char rgb[3] = {
                (unsigned char)(((c >> 11) & 0x1f) * 255 / 31),
                (unsigned char)(((c >> 5) & 0x3f) * 255 / 63),
                (unsigned char)((c & 0x1f) * 255 / 31),
            };
            fwrite(rgb, 1, 3, fp);
        }
    }
    return fclose(fp) == 0;
}

bool hal_fs_list(void (*cb)(char const *name, long size, bool dir, void *ctx), void *ctx)
{
    return pc_list_dir(data_dir, cb, ctx);
}
