#ifndef MMX2_TITLE_COMMON_H
#define MMX2_TITLE_COMMON_H

#include "helpers.h"

#define MAIN_STATE WRAM_GAME_MODE
#define SCREEN_STATE WRAM_GAME_STEP
#define SCENE_STATE WRAM_GAME_SUB_STEP
#define SCENE_STEP 0x003Bu
#define SCENE_PHASE 0x003Cu
#define PAD_PRESSED_HIGH (WRAM_PAD1_PRESSED + 1u)
#define SCENE_TIMER 0x00D6u
#define PLAYER_PAGE 0x09D8u
#define PAD_START 0x10u

static inline void yield_task(Game *g) {
    task_yield(g);
}

static inline void wait_frames(Game *g, uint8_t frames) {
    set_a8(g, frames);
    task_wait(g);
}

static inline void load_graphics(Game *g, uint8_t set) {
    g->y = set;
    load_graphics_set(g);
}

static inline void load_palettes(Game *g, uint8_t set) {
    g->y = set;
    load_palette_set(g);
}

static inline void clear_both_tilemaps(Game *g) {
    g->x = 0u;
    clear_tilemap(g);
    g->x = 1u;
    clear_tilemap(g);
}

static inline void reset_screen(Game *g) {
    clear_both_tilemaps(g);
    reset_display(g);
    clear_objects(g);
    clear_hdma(g);
    clear_screen(g);
}

static inline void restart_title_state(Game *g, uint8_t state) {
    set_obj8(g, MAIN_STATE, state);
    set_obj8(g, SCREEN_STATE, 0u);
    set_obj8(g, SCENE_STATE, 0u);
    set_obj8(g, SCENE_STEP, 0u);
    set_obj8(g, SCENE_PHASE, 0u);
}

#endif
