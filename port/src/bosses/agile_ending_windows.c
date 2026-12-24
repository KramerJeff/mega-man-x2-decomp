#include "helpers.h"

#define WINDOW_LINES 0x08D1u
#define COLOUR_LINES 0x08D8u
#define WINDOW_LINES_2 0x0952u
#define COLOUR_LINES_2 0x0962u
#define SKY_COLOUR_LINES 0x1E200u

static void copy_table(Game *g, uint32_t target, uint32_t source, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        set_ram8(g, target + i, rom8(g, source + i));
    }
}

ROUTINE(ending_set_windows) {
    reg_write8(g, 0x212Eu, 0x13u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x33u);
    set_ram8(g, WRAM_WINDOW_OBJ, 3u);
    copy_table(g, WINDOW_LINES, ENDING_SET_WINDOWS_DATA, 0x0Eu);
    copy_table(g, WINDOW_LINES_2, ENDING_SET_WINDOWS_DATA_2, 0x14u);
}

ROUTINE(ending_set_one_window) {
    copy_table(g, WINDOW_LINES, ENDING_SET_ONE_WINDOW_DATA, 7u);
    copy_table(g, WINDOW_LINES_2, ENDING_SET_ONE_WINDOW_DATA_2, 9u);
}

ROUTINE(ending_start_colour_subtract) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x84u);
    copy_table(g, COLOUR_LINES, ENDING_START_COLOUR_SUBTRACT_DATA, 7u);
    copy_table(g, COLOUR_LINES_2, ENDING_START_COLOUR_SUBTRACT_DATA_2, 0x49u);
}

ROUTINE(ending_start_colour_add) {
    set_ram8(g, WRAM_COLOUR_SELECT, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 3u);
    copy_table(g, COLOUR_LINES, ENDING_START_COLOUR_ADD_DATA, 7u);
    copy_table(g, COLOUR_LINES_2, ENDING_START_COLOUR_ADD_DATA_2, 0x2Eu);
}

ROUTINE(ending_clear_colour_lines) {
    for (uint32_t i = 0u; i < 0x0Fu; i++) {
        set_ram8(g, SKY_COLOUR_LINES + i, 0xE0u);
    }
}

ROUTINE(play_random_explosion_sound) {
    uint8_t roll = random8(g);
    g->x = (roll & 1u) ? 0x23u : 0x26u;
    play_sound_here(g, (uint8_t)g->x);
}

ROUTINE(spawn_effect_near) {
    random(g);
    set_ram16(g, 0x0004u, g->a & ram16(g, 0x0004u));
    set_ram16(g, 0x0000u, (uint16_t)(obj16(g, OBJ_X) + ram16(g, 0x0000u) + ram16(g, 0x0004u)));
    random(g);
    set_ram16(g, 0x0006u, g->a & ram16(g, 0x0006u));
    set_ram16(g, 0x0002u, (uint16_t)(obj16(g, OBJ_Y) + ram16(g, 0x0002u) + ram16(g, 0x0006u)));
    set_ram16(g, 0x0004u, 0x0508u);
    spawn_effect_at(g);
}
