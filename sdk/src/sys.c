// PlusSDK : informations système et journal en mémoire.
#include <plus/plus.h>
#include <plus/sys.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "hal.h"

/* Versions d'OS internes testées avec PlusOS (voir docs/RESEARCH.md). */
static char const *const tested_os[] = {
    "02.00.0000",
};

bool plus_sys_clock(int *hours, int *minutes)
{
    int h = 0, m = 0;
    if(!hal_clock(&h, &m)) return false;
    if(h < 0 || h > 23 || m < 0 || m > 59) return false;
    if(hours) *hours = h;
    if(minutes) *minutes = m;
    return true;
}

int32_t plus_sys_mem_free(void)
{
    return hal_mem_free();
}

char const *plus_sys_os_version(void)
{
    return hal_os_version();
}

bool plus_sys_os_tested(void)
{
    if(hal_platform() != PLUS_PLATFORM_CALC) return true;
    char const *v = hal_os_version();
    for(size_t i = 0; i < sizeof tested_os / sizeof *tested_os; i++)
        if(!strcmp(v, tested_os[i])) return true;
    return false;
}

/* --- Hasard --- */

static uint32_t rand_state = 2463534242u;

void plus_rand_seed(uint32_t seed)
{
    /* xorshift ne doit jamais partir de 0. */
    rand_state = seed ? seed : 2463534242u;
    plus_rand();
}

uint32_t plus_rand(void)
{
    uint32_t x = rand_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rand_state = x;
    return x;
}

uint32_t plus_rand_range(uint32_t n)
{
    return n ? plus_rand() % n : 0;
}

/* --- Journal --- */

static char log_buf[PLUS_LOG_LINES][PLUS_LOG_WIDTH];
static int log_first = 0, log_len = 0;

void plus_log(char const *fmt, ...)
{
    int slot;
    if(log_len < PLUS_LOG_LINES) {
        slot = (log_first + log_len) % PLUS_LOG_LINES;
        log_len++;
    }
    else {
        slot = log_first;
        log_first = (log_first + 1) % PLUS_LOG_LINES;
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(log_buf[slot], PLUS_LOG_WIDTH, fmt, args);
    va_end(args);
}

int plus_log_count(void)
{
    return log_len;
}

char const *plus_log_line(int i)
{
    if(i < 0 || i >= log_len) return "";
    return log_buf[(log_first + i) % PLUS_LOG_LINES];
}

void plus_log_clear(void)
{
    log_first = log_len = 0;
}
