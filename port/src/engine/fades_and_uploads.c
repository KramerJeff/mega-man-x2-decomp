#include "helpers.h"

#define FULL_BRIGHTNESS 0x0Fu
#define SCREEN_OFF 0x80u
#define FADE_TASK 0x40u

ROUTINE(fade_in_step) {
    uint8_t step = (uint8_t)g->y;
    uint8_t frames = (uint8_t)g->x;
    while (ram8(g, WRAM_BRIGHTNESS) != FULL_BRIGHTNESS) {
        uint8_t level = ram8(g, WRAM_BRIGHTNESS);
        uint8_t extra = level > FULL_BRIGHTNESS ? 1u : 0u;
        level = (uint8_t)((level + step + extra) & 0x7Fu);
        set_ram8(g, WRAM_BRIGHTNESS, level < FULL_BRIGHTNESS ? level : FULL_BRIGHTNESS);
        set_a8(g, frames);
        task_wait(g);
    }
}

ROUTINE(fade_in) {
    g->x = 2u;
    g->y = 1u;
    fade_in_step(g);
}

ROUTINE(fade_out_step) {
    uint8_t step = (uint8_t)g->y;
    uint8_t frames = (uint8_t)g->x;
    while ((ram8(g, WRAM_BRIGHTNESS) & FULL_BRIGHTNESS) != 0u) {
        uint8_t level = (uint8_t)(ram8(g, WRAM_BRIGHTNESS) - step);
        set_ram8(g, WRAM_BRIGHTNESS, level < 0x80u ? level : 0u);
        set_a8(g, frames);
        task_wait(g);
    }
    set_ram8(g, WRAM_BRIGHTNESS, SCREEN_OFF);
    task_yield(g);
}

ROUTINE(fade_out) {
    g->x = 2u;
    g->y = 1u;
    fade_out_step(g);
}

ROUTINE(task_fade_in) {
    fade_in(g);
    task_end(g);
}

ROUTINE(task_fade_out) {
    fade_out(g);
    task_end(g);
}
