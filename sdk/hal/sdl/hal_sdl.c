// PlusSDK : HAL PC (SDL2).
//
// Fenêtre de PLUS_W x PLUS_H pixels agrandie (x2 par défaut, variable
// d'environnement PLUSOS_SCALE = 1 à 4). Le clavier du PC imite celui de la
// Graph Math+ (table dans docs/SDK.md). Les fichiers vont dans le dossier
// PLUSOS_DATA, ou ./plusos-data par défaut.
#include "../../src/hal.h"
#include "../pc_list.h"
/* Le main() du jeu n'inclut pas SDL : pas besoin de SDL2main. */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#define make_dir(p) mkdir((p), 0755)
#endif

#define QUEUE_SIZE 64

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static plus_color_t fb[PLUS_W * PLUS_H];
static bool quit = false;
static char data_dir[400] = "plusos-data";

static struct hal_key_event queue[QUEUE_SIZE];
static int q_head = 0, q_len = 0;

bool hal_init(void)
{
    SDL_SetMainReady();
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return false;
    }

    int scale = 2;
    char const *env = getenv("PLUSOS_SCALE");
    if(env) scale = atoi(env);
    if(scale < 1) scale = 1;
    if(scale > 4) scale = 4;

    window = SDL_CreateWindow("PlusOS", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, PLUS_W * scale, PLUS_H * scale, 0);
    if(!window) goto fail;
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if(!renderer) renderer = SDL_CreateRenderer(window, -1, 0);
    if(!renderer) goto fail;
    SDL_RenderSetLogicalSize(renderer, PLUS_W, PLUS_H);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING, PLUS_W, PLUS_H);
    if(!texture) goto fail;

    env = getenv("PLUSOS_DATA");
    if(env && *env) snprintf(data_dir, sizeof data_dir, "%s", env);
    make_dir(data_dir);   /* sans effet s'il existe déjà */

    quit = false;
    q_head = q_len = 0;
    return true;

fail:
    fprintf(stderr, "SDL : %s\n", SDL_GetError());
    hal_quit();
    return false;
}

void hal_quit(void)
{
    if(texture) SDL_DestroyTexture(texture);
    if(renderer) SDL_DestroyRenderer(renderer);
    if(window) SDL_DestroyWindow(window);
    texture = NULL;
    renderer = NULL;
    window = NULL;
    SDL_Quit();
}

plus_platform_t hal_platform(void) { return PLUS_PLATFORM_PC; }
char const *hal_platform_name(void) { return "PC (SDL2)"; }

plus_color_t *hal_framebuffer(void) { return fb; }

static void save_screenshot(void)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(fb, PLUS_W, PLUS_H, 16,
        PLUS_W * 2, SDL_PIXELFORMAT_RGB565);
    if(!s) return;
    char path[512];
    snprintf(path, sizeof path, "%s/capture-%u.bmp", data_dir, SDL_GetTicks());
    if(SDL_SaveBMP(s, path) == 0) printf("Capture : %s\n", path);
    SDL_FreeSurface(s);
}

static plus_key_t translate(SDL_Keycode k)
{
    switch(k) {
    case SDLK_UP: return PLUS_KEY_UP;
    case SDLK_DOWN: return PLUS_KEY_DOWN;
    case SDLK_LEFT: return PLUS_KEY_LEFT;
    case SDLK_RIGHT: return PLUS_KEY_RIGHT;
    case SDLK_SPACE: return PLUS_KEY_OK;
    case SDLK_ESCAPE: return PLUS_KEY_BACK;
    case SDLK_HOME: return PLUS_KEY_HOME;
    case SDLK_F1: return PLUS_KEY_TAB_PREV;
    case SDLK_F2: return PLUS_KEY_TAB_NEXT;
    case SDLK_PAGEUP: return PLUS_KEY_PAGE_UP;
    case SDLK_PAGEDOWN: return PLUS_KEY_PAGE_DOWN;
    case SDLK_F3: return PLUS_KEY_SETTINGS;
    case SDLK_F4: return PLUS_KEY_CATALOG;
    case SDLK_F5: return PLUS_KEY_TOOLS;
    case SDLK_F6: return PLUS_KEY_VARIABLE;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return PLUS_KEY_SHIFT;
    case SDLK_LCTRL: case SDLK_RCTRL: return PLUS_KEY_ALPHA;
    case SDLK_BACKSPACE: return PLUS_KEY_DEL;
    case SDLK_DELETE: return PLUS_KEY_AC;
    case SDLK_RETURN: case SDLK_KP_ENTER: return PLUS_KEY_EXE;
    case SDLK_x: return PLUS_KEY_XOT;
    case SDLK_f: return PLUS_KEY_FRAC;
    case SDLK_r: return PLUS_KEY_SQRT;
    case SDLK_p: return PLUS_KEY_POWER;
    case SDLK_q: return PLUS_KEY_SQUARE;
    case SDLK_e: return PLUS_KEY_EXPFUN;
    case SDLK_COMMA: return PLUS_KEY_COMMA;
    case SDLK_s: return PLUS_KEY_SIN;
    case SDLK_c: return PLUS_KEY_COS;
    case SDLK_t: return PLUS_KEY_TAN;
    case SDLK_LEFTBRACKET: return PLUS_KEY_LEFTP;
    case SDLK_RIGHTBRACKET: return PLUS_KEY_RIGHTP;
    case SDLK_0: case SDLK_KP_0: return PLUS_KEY_0;
    case SDLK_1: case SDLK_KP_1: return PLUS_KEY_1;
    case SDLK_2: case SDLK_KP_2: return PLUS_KEY_2;
    case SDLK_3: case SDLK_KP_3: return PLUS_KEY_3;
    case SDLK_4: case SDLK_KP_4: return PLUS_KEY_4;
    case SDLK_5: case SDLK_KP_5: return PLUS_KEY_5;
    case SDLK_6: case SDLK_KP_6: return PLUS_KEY_6;
    case SDLK_7: case SDLK_KP_7: return PLUS_KEY_7;
    case SDLK_8: case SDLK_KP_8: return PLUS_KEY_8;
    case SDLK_9: case SDLK_KP_9: return PLUS_KEY_9;
    case SDLK_PERIOD: case SDLK_KP_PERIOD: return PLUS_KEY_DOT;
    case SDLK_k: return PLUS_KEY_EXP10;
    case SDLK_n: return PLUS_KEY_NEG;
    case SDLK_KP_PLUS: case SDLK_EQUALS: return PLUS_KEY_PLUS;
    case SDLK_KP_MINUS: case SDLK_MINUS: return PLUS_KEY_MINUS;
    case SDLK_KP_MULTIPLY: return PLUS_KEY_MUL;
    case SDLK_KP_DIVIDE: case SDLK_SLASH: return PLUS_KEY_DIV;
    default: return PLUS_KEY_NONE;
    }
}

static void push(plus_key_t key, bool down)
{
    if(key == PLUS_KEY_NONE || q_len == QUEUE_SIZE) return;
    queue[(q_head + q_len) % QUEUE_SIZE] = (struct hal_key_event){ key, down };
    q_len++;
}

static void pump_sdl(void)
{
    SDL_Event e;
    while(SDL_PollEvent(&e)) {
        if(e.type == SDL_QUIT) quit = true;
        else if(e.type == SDL_KEYDOWN && !e.key.repeat) {
            if(e.key.keysym.sym == SDLK_F12) save_screenshot();
            else push(translate(e.key.keysym.sym), true);
        }
        else if(e.type == SDL_KEYUP) {
            push(translate(e.key.keysym.sym), false);
        }
    }
}

void hal_present(void)
{
    SDL_UpdateTexture(texture, NULL, fb, PLUS_W * (int)sizeof *fb);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
    pump_sdl();
}

bool hal_poll_key(struct hal_key_event *ev)
{
    pump_sdl();
    if(q_len == 0) return false;
    *ev = queue[q_head];
    q_head = (q_head + 1) % QUEUE_SIZE;
    q_len--;
    return true;
}

void hal_idle(void)
{
    SDL_Delay(2);
}

bool hal_quit_requested(void)
{
    return quit;
}

uint32_t hal_time_ms(void) { return SDL_GetTicks(); }
void hal_sleep_ms(uint32_t ms) { SDL_Delay(ms); }

bool hal_fs_path(char const *name, char *out, size_t out_size)
{
    int n = snprintf(out, out_size, "%s/%s", data_dir, name);
    return n > 0 && (size_t)n < out_size;
}

bool hal_key_held(plus_key_t key)
{
    pump_sdl();
    int n = 0;
    Uint8 const *state = SDL_GetKeyboardState(&n);
    for(int sc = 0; sc < n; sc++) {
        if(state[sc] && translate(SDL_GetKeyFromScancode((SDL_Scancode)sc)) == key)
            return true;
    }
    return false;
}

void hal_emergency_exit(void) { quit = true; }

bool hal_clock(int *hours, int *minutes)
{
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    if(!tm) return false;
    *hours = tm->tm_hour;
    *minutes = tm->tm_min;
    return true;
}

int32_t hal_mem_free(void) { return -1; }

char const *hal_os_version(void)
{
    return SDL_GetPlatform();
}

bool hal_fs_list(void (*cb)(char const *name, long size, bool dir, void *ctx), void *ctx)
{
    return pc_list_dir(data_dir, cb, ctx);
}
