// PlusSDK : initialisation, temps et cadence d'images.
#include <plus/plus.h>
#include "hal.h"

void input_reset(void);

static uint32_t time_base = 0;
static uint32_t frame_ms = 33;
static uint32_t last_frame = 0;

bool plus_init(void)
{
    if(!hal_init()) return false;
    time_base = hal_time_ms();
    last_frame = 0;
    frame_ms = 33;
    input_reset();
    plus_gfx_clip_reset();
    return true;
}

void plus_quit(void)
{
    hal_quit();
}

plus_platform_t plus_platform(void)
{
    return hal_platform();
}

char const *plus_platform_name(void)
{
    return hal_platform_name();
}

uint32_t plus_time_ms(void)
{
    return hal_time_ms() - time_base;
}

void plus_time_sleep_ms(uint32_t ms)
{
    hal_sleep_ms(ms);
}

void plus_frame_set_fps(int fps)
{
    if(fps < 1) fps = 1;
    if(fps > 120) fps = 120;
    frame_ms = (uint32_t)(1000 / fps);
}

uint32_t plus_frame_wait(void)
{
    uint32_t now = plus_time_ms();
    uint32_t elapsed = now - last_frame;
    if(elapsed < frame_ms) {
        hal_sleep_ms(frame_ms - elapsed);
        now = plus_time_ms();
    }
    uint32_t duration = now - last_frame;
    last_frame = now;
    return duration;
}
